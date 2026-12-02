#ifndef WALNUT_MEMO_HPP
#define WALNUT_MEMO_HPP

#include "walnut_runtime.hpp"

#include <cstdint>
#include <cstring>
#include <deque>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <tuple>
#include <type_traits>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>

namespace walnut_rt {
namespace memo_detail {

template <typename T, typename = void>
struct has_std_hash : std::false_type {};

template <typename T>
struct has_std_hash<T, std::void_t<decltype(std::hash<T>{}(std::declval<const T&>()))>> : std::true_type {};

template <typename T, typename = void>
struct has_member_hash : std::false_type {};

template <typename T>
struct has_member_hash<T, std::void_t<decltype(std::declval<const T&>().hash())>> : std::true_type {};

inline std::size_t mix(std::size_t seed, std::size_t h) noexcept {
    return seed ^ (h + 0x9e3779b97f4a7c15ull + (seed << 6) + (seed >> 2));
}

inline std::size_t bytes_hash(const void* p, std::size_t n) noexcept {
    const unsigned char* b = static_cast<const unsigned char*>(p);
    std::uint64_t h = 1469598103934665603ull;
    for (std::size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 1099511628211ull;
    return static_cast<std::size_t>(h);
}

template <typename H>
std::size_t to_size(const H& h) {
    if constexpr (std::is_integral_v<H>) return static_cast<std::size_t>(h);
    else if constexpr (std::is_constructible_v<std::uint64_t, const H&>) return static_cast<std::size_t>(static_cast<std::uint64_t>(h));
    else if constexpr (std::is_trivially_copyable_v<H>) return bytes_hash(&h, sizeof(H));
    else return 0;
}

template <typename T>
std::size_t hash_one(const T& v) {
    if constexpr (std::is_pointer_v<T>) return std::hash<const void*>{}(static_cast<const void*>(v));
    else if constexpr (has_std_hash<T>::value) return std::hash<T>{}(v);
    else if constexpr (has_member_hash<T>::value) return to_size(v.hash());
    else if constexpr (std::has_unique_object_representations_v<T>) return bytes_hash(&v, sizeof(T));
    else return 0;
}

template <typename Tuple, std::size_t... I>
std::size_t hash_tuple(const Tuple& t, std::index_sequence<I...>) {
    std::size_t seed = std::tuple_size<Tuple>::value;
    ((seed = mix(seed, hash_one(std::get<I>(t)))), ...);
    return seed;
}

struct table_base {
    virtual ~table_base() = default;
    virtual void clear_all() = 0;
    virtual void erase_key(const std::type_info& type, const void* key) = 0;
};

inline std::mutex& registry_mutex() {
    static std::mutex* m = new std::mutex();
    return *m;
}

inline std::multimap<std::string, table_base*>& registry() {
    static auto* r = new std::multimap<std::string, table_base*>();
    return *r;
}

} // namespace memo_detail

template <typename... A>
std::tuple<std::decay_t<A>...> memo_key(const A&... args) {
    return std::tuple<std::decay_t<A>...>(args...);
}

template <typename R, bool ThreadSafe, typename K>
class memo_table final : public memo_detail::table_base {
    struct entry {
        K             key;
        R             value;
        std::uint64_t serial;
    };

    using equal_fn = bool (*)(const K&, const K&);

    std::unordered_map<std::size_t, std::vector<entry>> m_buckets;
    std::deque<std::pair<std::size_t, std::uint64_t>>   m_order;
    std::string                                         m_id;
    equal_fn                                            m_equal;
    std::size_t                                         m_capacity;
    std::size_t                                         m_size = 0;
    std::uint64_t                                       m_serial = 0;
    mutable std::mutex                                  m_mutex;

    struct guard {
        std::mutex* m;
        explicit guard(std::mutex& mx) : m(ThreadSafe ? &mx : nullptr) { if (m) m->lock(); }
        ~guard() { if (m) m->unlock(); }
        guard(const guard&) = delete;
        guard& operator=(const guard&) = delete;
    };

    static std::size_t hash_of(const K& key) {
        return memo_detail::hash_tuple(key, std::make_index_sequence<std::tuple_size<K>::value>{});
    }

    const R* find(std::size_t h, const K& key) const {
        auto it = m_buckets.find(h);
        if (it == m_buckets.end()) return nullptr;
        for (const entry& e : it->second) if (m_equal(e.key, key)) return &e.value;
        return nullptr;
    }

    void drop(std::size_t h, std::uint64_t serial) {
        auto it = m_buckets.find(h);
        if (it == m_buckets.end()) return;
        std::vector<entry>& bucket = it->second;
        for (std::size_t i = 0; i < bucket.size(); ++i) {
            if (bucket[i].serial != serial) continue;
            bucket.erase(bucket.begin() + static_cast<std::ptrdiff_t>(i));
            --m_size;
            break;
        }
        if (bucket.empty()) m_buckets.erase(it);
    }

    void erase_locked(const K& key) {
        const std::size_t h = hash_of(key);
        auto it = m_buckets.find(h);
        if (it == m_buckets.end()) return;
        std::vector<entry>& bucket = it->second;
        for (std::size_t i = 0; i < bucket.size(); ++i) {
            if (!m_equal(bucket[i].key, key)) continue;
            bucket.erase(bucket.begin() + static_cast<std::ptrdiff_t>(i));
            --m_size;
            break;
        }
        if (bucket.empty()) m_buckets.erase(it);
    }

public:
    memo_table(const char* id, std::size_t capacity, equal_fn equal) : m_id(id), m_equal(equal), m_capacity(capacity) {
        std::lock_guard<std::mutex> lock(memo_detail::registry_mutex());
        memo_detail::registry().emplace(m_id, this);
    }

    ~memo_table() override {
        std::lock_guard<std::mutex> lock(memo_detail::registry_mutex());
        auto range = memo_detail::registry().equal_range(m_id);
        for (auto it = range.first; it != range.second; ++it) {
            if (it->second != this) continue;
            memo_detail::registry().erase(it);
            break;
        }
    }

    memo_table(const memo_table&) = delete;
    memo_table& operator=(const memo_table&) = delete;

    template <typename F>
    R get(const K& key, F&& compute) {
        const std::size_t h = hash_of(key);
        {
            guard g(m_mutex);
            if (const R* hit = find(h, key)) return *hit;
        }

        R value = compute();
        guard g(m_mutex);
        if (const R* hit = find(h, key)) return *hit;

        if (m_capacity) {
            while (m_size >= m_capacity && !m_order.empty()) {
                const std::pair<std::size_t, std::uint64_t> oldest = m_order.front();
                m_order.pop_front();
                drop(oldest.first, oldest.second);
            }
        }

        const std::uint64_t serial = ++m_serial;
        m_buckets[h].push_back(entry{ key, value, serial });
        ++m_size;
        if (m_capacity) m_order.emplace_back(h, serial);
        return value;
    }

    std::size_t size() const {
        guard g(m_mutex);
        return m_size;
    }

    void clear_all() override {
        guard g(m_mutex);
        m_buckets.clear();
        m_order.clear();
        m_size = 0;
    }

    void erase_key(const std::type_info& type, const void* key) override {
        if (type != typeid(K)) return;
        guard g(m_mutex);
        erase_locked(*static_cast<const K*>(key));
    }
};

inline void memo_clear(const char* id) {
    std::vector<memo_detail::table_base*> tables;
    {
        std::lock_guard<std::mutex> lock(memo_detail::registry_mutex());
        auto range = memo_detail::registry().equal_range(id);
        for (auto it = range.first; it != range.second; ++it) tables.push_back(it->second);
    }
    for (memo_detail::table_base* t : tables) t->clear_all();
}

template <typename K>
void memo_erase(const char* id, const K& key) {
    std::vector<memo_detail::table_base*> tables;
    {
        std::lock_guard<std::mutex> lock(memo_detail::registry_mutex());
        auto range = memo_detail::registry().equal_range(id);
        for (auto it = range.first; it != range.second; ++it) tables.push_back(it->second);
    }
    for (memo_detail::table_base* t : tables) t->erase_key(typeid(K), &key);
}

} // namespace walnut_rt

#endif // WALNUT_MEMO_HPP

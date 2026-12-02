#ifndef WALNUT_LAZY_HPP
#define WALNUT_LAZY_HPP

#include "walnut_runtime.hpp"

#include <algorithm>
#include <atomic>
#include <new>
#include <string>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace walnut_rt {
namespace lazy_detail {

inline std::vector<const void*>& computing() {
    thread_local std::vector<const void*> cells;
    return cells;
}

inline bool is_computing(const void* cell) {
    const std::vector<const void*>& cells = computing();
    return std::find(cells.begin(), cells.end(), cell) != cells.end();
}

struct computing_guard {
    const void* cell;
    explicit computing_guard(const void* c) : cell(c) { computing().push_back(c); }
    ~computing_guard() {
        std::vector<const void*>& cells = computing();
        auto it = std::find(cells.begin(), cells.end(), cell);
        if (it != cells.end()) cells.erase(it);
    }
    computing_guard(const computing_guard&) = delete;
    computing_guard& operator=(const computing_guard&) = delete;
};

[[noreturn]] inline void while_computing(const char* name, const char* action) {
    fail(std::string("the lazy value '") + name + "' was " + action + " while its own value was being computed");
}

} // namespace lazy_detail

template <typename T, bool ThreadSafe>
class lazy_cell {
    static constexpr unsigned char empty_state = 0;
    static constexpr unsigned char ready_state = 1;
    static constexpr unsigned char busy_state  = 2;

    using state_type = std::conditional_t<ThreadSafe, std::atomic<unsigned char>, unsigned char>;

    alignas(T) unsigned char m_buf[sizeof(T)];
    state_type m_state{empty_state};

    T* ptr() noexcept { return std::launder(reinterpret_cast<T*>(m_buf)); }
    const T* ptr() const noexcept { return std::launder(reinterpret_cast<const T*>(m_buf)); }

    unsigned char load() const noexcept {
        if constexpr (ThreadSafe) return m_state.load(std::memory_order_acquire);
        else return m_state;
    }

    void store(unsigned char s) noexcept {
        if constexpr (ThreadSafe) m_state.store(s, std::memory_order_release);
        else m_state = s;
    }

    unsigned char acquire(const char* name, const char* action) {
        if constexpr (ThreadSafe) {
            if (lazy_detail::is_computing(this)) {
                if (name) lazy_detail::while_computing(name, action);
                return busy_state;
            }

            for (;;) {
                unsigned char s = m_state.load(std::memory_order_acquire);
                if (s != busy_state && m_state.compare_exchange_weak(s, busy_state, std::memory_order_acquire)) return s;
                std::this_thread::yield();
            }
        } else {
            if (m_state == busy_state) {
                if (name) lazy_detail::while_computing(name, action);
                return busy_state;
            }

            const unsigned char s = m_state;
            m_state = busy_state;
            return s;
        }
    }

    void take(lazy_cell& from, bool move) {
        const unsigned char s = from.acquire(nullptr, nullptr);
        if (s == busy_state) return;

        if (s == ready_state) {
            try {
                if (move) ::new (static_cast<void*>(m_buf)) T(std::move(*from.ptr()));
                else      ::new (static_cast<void*>(m_buf)) T(*from.ptr());
            } catch (...) {
                from.store(s);
                throw;
            }

            store(ready_state);
            if (move) { from.ptr()->~T(); from.store(empty_state); return; }
        }

        from.store(s);
    }

    void replace_with(lazy_cell&& other) {
        const unsigned char s = acquire(nullptr, nullptr);
        if (s == busy_state) return;
        if (s == ready_state) ptr()->~T();

        if (other.load() == ready_state) {
            try {
                ::new (static_cast<void*>(m_buf)) T(std::move(*other.ptr()));
            } catch (...) {
                store(empty_state);
                throw;
            }
            store(ready_state);
            return;
        }

        store(empty_state);
    }

public:
    lazy_cell() noexcept {}

    lazy_cell(const T& value) {
        ::new (static_cast<void*>(m_buf)) T(value);
        store(ready_state);
    }

    lazy_cell(T&& value) {
        ::new (static_cast<void*>(m_buf)) T(std::move(value));
        store(ready_state);
    }

    lazy_cell(const lazy_cell& other) { take(const_cast<lazy_cell&>(other), false); }

    lazy_cell(lazy_cell&& other) { take(other, true); }

    lazy_cell& operator=(const lazy_cell& other) {
        if (this != &other) {
            lazy_cell copy(other);
            replace_with(std::move(copy));
        }
        return *this;
    }

    lazy_cell& operator=(lazy_cell&& other) {
        if (this != &other) {
            lazy_cell moved(std::move(other));
            replace_with(std::move(moved));
        }
        return *this;
    }

    ~lazy_cell() {
        if (load() == ready_state) ptr()->~T();
    }

    bool ready() const noexcept { return load() == ready_state; }

    template <typename F>
    T& get(F&& make, const char* name) {
        if (load() == ready_state) return *ptr();

        if constexpr (ThreadSafe) {
            if (lazy_detail::is_computing(this)) lazy_detail::while_computing(name, "read");

            for (;;) {
                unsigned char s = m_state.load(std::memory_order_acquire);
                if (s == ready_state) return *ptr();

                if (s == empty_state && m_state.compare_exchange_weak(s, busy_state, std::memory_order_acquire)) {
                    lazy_detail::computing_guard guard(this);
                    try {
                        ::new (static_cast<void*>(m_buf)) T(make());
                    } catch (...) {
                        store(empty_state);
                        throw;
                    }
                    store(ready_state);
                    return *ptr();
                }

                std::this_thread::yield();
            }
        } else {
            if (m_state == busy_state) lazy_detail::while_computing(name, "read");
            m_state = busy_state;

            try {
                ::new (static_cast<void*>(m_buf)) T(make());
            } catch (...) {
                m_state = empty_state;
                throw;
            }

            m_state = ready_state;
            return *ptr();
        }
    }

    T& set(T value, const char* name) {
        const unsigned char s = acquire(name, "assigned");
        if (s == ready_state) ptr()->~T();

        try {
            ::new (static_cast<void*>(m_buf)) T(std::move(value));
        } catch (...) {
            store(empty_state);
            throw;
        }

        store(ready_state);
        return *ptr();
    }

    void reset(const char* name) {
        const unsigned char s = acquire(name, "invalidated");
        if (s == ready_state) ptr()->~T();
        store(empty_state);
    }
};

template <typename T, bool ThreadSafe, typename F>
class lazy_local {
    mutable lazy_cell<T, ThreadSafe> m_own;
    lazy_cell<T, ThreadSafe>* m_cell;
    F m_make;
    const char* m_name;

public:
    lazy_local(lazy_cell<T, ThreadSafe>* shared, F make, const char* name) : m_cell(shared ? shared : &m_own), m_make(std::move(make)), m_name(name) {}

    lazy_local(const lazy_local& other) : m_cell(&m_own), m_make(other.m_make), m_name(other.m_name) {
        if (other.m_cell != &other.m_own) m_cell = other.m_cell;
        else m_own.set(T(other.get()), m_name);
    }

    lazy_local& operator=(const lazy_local&) = delete;

    T& get() const { return m_cell->get(m_make, m_name); }
    T& set(T value) const { return m_cell->set(std::move(value), m_name); }
    void reset() const { m_cell->reset(m_name); }
};

template <typename T, bool ThreadSafe, typename F>
lazy_local<T, ThreadSafe, F> make_lazy_local(lazy_cell<T, ThreadSafe>* shared, F make, const char* name) {
    return lazy_local<T, ThreadSafe, F>(shared, std::move(make), name);
}

template <typename T, bool ThreadSafe>
class lazy_global {
    lazy_cell<T, ThreadSafe> m_cell;
    T (*m_make)() = nullptr;
    const char* m_name = "";

public:
    lazy_global() noexcept {}
    lazy_global(const lazy_global&) = delete;
    lazy_global& operator=(const lazy_global&) = delete;

    void init_lazy(T (*make)(), const char* name) noexcept {
        m_make = make;
        m_name = name;
    }

    bool ready() const noexcept { return m_cell.ready(); }

    T& get() {
        if (!m_make && !m_cell.ready()) fail(std::string("the lazy global '") + m_name + "' was read before its file was initialized");
        return m_cell.get(m_make, m_name);
    }

    T& set(T value) { return m_cell.set(std::move(value), m_name); }

    void reset() { m_cell.reset(m_name); }
};

} // namespace walnut_rt

#endif // WALNUT_LAZY_HPP

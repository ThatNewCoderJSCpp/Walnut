#ifndef WALNUT_CRYPTO_HPP
#define WALNUT_CRYPTO_HPP

#include "walnut_runtime.hpp"
#include "fizmo/../crypto.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

namespace walnut_rt {
namespace crypt {

namespace fc = fizmo::crypto;

template <typename... T>
struct tag {};

struct api {};

template <typename D>
inline std::string raw(const D& d) { return std::string(reinterpret_cast<const char*>(d.data()), d.size()); }

inline std::string raw_bytes(const std::vector<std::uint8_t>& v) { return std::string(reinterpret_cast<const char*>(v.data()), v.size()); }

inline std::string sha1(const std::string& s) { return raw(fc::SHA1::hash(s)); }
inline std::string sha224(const std::string& s) { return raw(fc::SHA224::hash(s)); }
inline std::string sha256(const std::string& s) { return raw(fc::SHA256::hash(s)); }
inline std::string sha384(const std::string& s) { return raw(fc::SHA384::hash(s)); }
inline std::string sha512(const std::string& s) { return raw(fc::SHA512::hash(s)); }

inline std::string hmac(long long algo, const std::string& key, const std::string& data) {
    switch (algo) {
        case 0: return raw(fc::HMAC<fc::SHA1>::mac(key, data));
        case 1: return raw(fc::HMAC<fc::SHA224>::mac(key, data));
        case 3: return raw(fc::HMAC<fc::SHA384>::mac(key, data));
        case 4: return raw(fc::HMAC<fc::SHA512>::mac(key, data));
        default: return raw(fc::HMAC<fc::SHA256>::mac(key, data));
    }
}

inline std::string pbkdf2(long long algo, const std::string& password, const std::string& salt, long long iterations, long long length) {
    if (iterations <= 0 || iterations > 0xFFFFFFFFLL) fail("pbkdf2 needs from 1 to 4294967295 iterations");
    if (length <= 0) fail("pbkdf2 needs a positive output length");
    if (salt.size() < 8) fail("pbkdf2: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    const auto it  = static_cast<std::uint32_t>(iterations);
    const auto len = static_cast<std::size_t>(length);
    switch (algo) {
        case 0: return raw_bytes(fc::pbkdf2<fc::SHA1>(password.data(), password.size(), salt.data(), salt.size(), it, len));
        case 4: return raw_bytes(fc::pbkdf2<fc::SHA512>(password.data(), password.size(), salt.data(), salt.size(), it, len));
        default: return raw_bytes(fc::pbkdf2<fc::SHA256>(password.data(), password.size(), salt.data(), salt.size(), it, len));
    }
}

inline std::string hkdf(long long algo, const std::string& salt, const std::string& key, const std::string& info, long long length) {
    if (length <= 0) fail("hkdf needs a positive output length");
    const auto len = static_cast<std::size_t>(length);
    try {
        switch (algo) {
            case 4: return raw_bytes(fc::hkdf<fc::SHA512>(salt.data(), salt.size(), key.data(), key.size(), info.data(), info.size(), len));
            default: return raw_bytes(fc::hkdf<fc::SHA256>(salt.data(), salt.size(), key.data(), key.size(), info.data(), info.size(), len));
        }
    } catch (const std::exception& e) {
        fail(std::string("hkdf: ") + e.what());
    }
}

inline std::string to_hex(const std::string& s, bool upper) { return fc::to_hex(s, upper); }

inline std::string from_hex(const std::string& s) {
    std::vector<std::uint8_t> out;
    if (!fc::from_hex(s, out)) fail("'" + s + "' isn't valid hexadecimal");
    return raw_bytes(out);
}

inline bool is_hex(const std::string& s) {
    std::vector<std::uint8_t> out;
    return fc::from_hex(s, out);
}

inline std::string base64_encode(const std::string& s, bool pad) { return fc::base64_encode(s, pad); }
inline std::string base64url_encode(const std::string& s, bool pad) { return fc::base64url_encode(s, pad); }
inline std::string base32_encode(const std::string& s, bool pad) { return fc::base32_encode(s.data(), s.size(), pad); }

inline std::string base64_decode(const std::string& s) {
    std::vector<std::uint8_t> out;
    if (!fc::base64_decode(s, out)) fail("the text isn't valid base64");
    return raw_bytes(out);
}

inline std::string base64url_decode(const std::string& s) {
    std::vector<std::uint8_t> out;
    if (!fc::base64url_decode(s, out)) fail("the text isn't valid base64url");
    return raw_bytes(out);
}

inline std::string base32_decode(const std::string& s) {
    std::vector<std::uint8_t> out;
    if (!fc::base32_decode(s, out)) fail("the text isn't valid base32");
    return raw_bytes(out);
}

inline std::string url_encode(const std::string& s, bool plus) { return fc::url_encode(s, plus); }
inline std::string url_decode(const std::string& s, bool plus) { return fc::url_decode(s, plus); }

inline std::string random_token(long long bytes) { return fc::random_token(static_cast<std::size_t>(bytes > 0 ? bytes : 32)); }
inline std::string random_token_base64url(long long bytes) { return fc::random_token_base64url(static_cast<std::size_t>(bytes > 0 ? bytes : 32)); }
inline std::string uuid_v4() { return fc::uuid_v4(); }

inline std::string random_bytes(long long count) {
    if (count <= 0) return std::string();
    return from_hex(fc::random_token(static_cast<std::size_t>(count)));
}

inline bool secure_equals(const std::string& a, const std::string& b) { return fc::secure_equals(a, b); }

inline fc::Argon2Params password_settings(long long memory_kib, long long iterations, long long parallelism, long long hash_length) {
    if (iterations < 1 || iterations > 0xFFFFFFFFLL) fail("password settings: the iterations have to be from 1 to 4294967295, not " + std::to_string(iterations));
    if (parallelism < 1 || parallelism > 255) fail("password settings: the parallelism has to be from 1 to 255, not " + std::to_string(parallelism));
    if (memory_kib < 8 * parallelism || memory_kib > 0xFFFFFFFFLL) fail("password settings: the memory has to be at least 8 KiB for each lane of parallelism (" + std::to_string(8 * parallelism) + " KiB here) and at most 4 TiB, not " + std::to_string(memory_kib) + " KiB");
    if (hash_length < 16 || hash_length > 1024) fail("password settings: the hash length has to be from 16 to 1024 bytes, not " + std::to_string(hash_length));
    fc::Argon2Params p;
    p.type = fc::Argon2Type::id;
    p.memory_kib = static_cast<std::uint32_t>(memory_kib);
    p.iterations = static_cast<std::uint32_t>(iterations);
    p.parallelism = static_cast<std::uint32_t>(parallelism);
    p.hash_length = static_cast<std::uint32_t>(hash_length);
    return p;
}

inline fc::Argon2Params password_settings(unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    if (salt_length < 8 || salt_length > 1024) fail("password settings: the salt length has to be from 8 to 1024 bytes, not " + std::to_string(salt_length));
    const auto clip = [](unsigned long long v) { return static_cast<long long>(v > 0x7FFFFFFFFFFFFFFFULL ? 0x7FFFFFFFFFFFFFFFULL : v); };
    fc::Argon2Params p = password_settings(clip(memory_kib), clip(iterations), clip(parallelism), clip(hash_length));
    p.salt_length = static_cast<std::uint32_t>(salt_length);
    return p;
}

inline void check_pepper(const std::string& pepper, const char* what) {
    if (pepper.size() < 16) fail(std::string(what) + ": the pepper has to be at least 16 bytes, not " + std::to_string(pepper.size()) + "; generate_key() makes a 32-byte one");
}

inline fc::PasswordStrength strength_of(long long level) {
    switch (level) {
        case 0: return fc::PasswordStrength::minimum;
        case 2: return fc::PasswordStrength::moderate;
        case 3: return fc::PasswordStrength::sensitive;
        default: return fc::PasswordStrength::interactive;
    }
}

inline long long strength_memory(long long level) { return static_cast<long long>(fc::Argon2Params::of(strength_of(level)).memory_kib); }
inline long long strength_iterations(long long level) { return static_cast<long long>(fc::Argon2Params::of(strength_of(level)).iterations); }

template <typename Fn>
inline auto crypto_guard(Fn&& fn) -> decltype(fn()) {
    try {
        return fn();
    } catch (const std::bad_alloc&) {
        fail("not enough memory for the password settings; use less memory or a lower strength");
    } catch (const std::invalid_argument& e) {
        fail(e.what());
    }
}

inline std::string hash_password(const std::string& password, long long memory_kib, long long iterations, long long parallelism, long long hash_length) {
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, hash_length);
    return crypto_guard([&] { return fc::hash_password(password, p); });
}

inline bool verify_password(const std::string& password, const std::string& encoded) {
    return crypto_guard([&] { return fc::verify_password(password, encoded); });
}

inline std::string hash_password_salted(const std::string& password, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, hash_length, salt_length);
    return crypto_guard([&] { return fc::hash_password(password, p); });
}

inline std::string hash_password_peppered(const std::string& password, const std::string& pepper, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    check_pepper(pepper, "hash_password_with_pepper");
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, hash_length, salt_length);
    return crypto_guard([&] { return fc::hash_password(password, p, pepper); });
}

inline bool verify_password_peppered(const std::string& password, const std::string& encoded, const std::string& pepper) {
    check_pepper(pepper, "verify_password_with_pepper");
    return crypto_guard([&] { return fc::verify_password(password, encoded, pepper); });
}

inline std::string generate_salt(unsigned long long length) {
    if (length < 8 || length > 1024) fail("generate_salt: the length has to be from 8 to 1024 bytes, not " + std::to_string(length));
    return fc::generate_salt(static_cast<std::size_t>(length));
}

inline bool password_needs_rehash_salted(const std::string& encoded, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    return fc::password_needs_rehash(encoded, password_settings(memory_kib, iterations, parallelism, hash_length, salt_length));
}

inline std::string argon2id_secret(const std::string& password, const std::string& salt, const std::string& secret, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, unsigned long long length) {
    if (salt.size() < 8) fail("argon2id: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    if (length < 4 || length > 0xFFFFFFFFULL) fail("argon2id: the length has to be from 4 to 4294967295 bytes");
    fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32, 16);
    p.hash_length = static_cast<std::uint32_t>(length);
    return crypto_guard([&] { return raw_bytes(fc::argon2(p, password, salt, secret)); });
}

inline std::string derive_key_unsigned(const std::string& password, const std::string& salt, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism) {
    if (salt.size() < 8) fail("derive_key: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32, 16);
    return crypto_guard([&] { return fc::derive_key(password, salt, p); });
}

inline std::string encrypt_with_password_unsigned(const std::string& password, const std::string& plaintext, unsigned long long memory_kib, unsigned long long iterations, unsigned long long parallelism, const std::string& associated) {
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32, 16);
    return crypto_guard([&] { return fc::encrypt_with_password(password, plaintext, p, associated); });
}

inline unsigned long long strength_memory_unsigned(long long level) { return static_cast<unsigned long long>(fc::Argon2Params::of(strength_of(level)).memory_kib); }
inline unsigned long long strength_iterations_unsigned(long long level) { return static_cast<unsigned long long>(fc::Argon2Params::of(strength_of(level)).iterations); }

inline bool is_password_hash(const std::string& encoded) {
    fc::Argon2Params p;
    std::vector<std::uint8_t> salt;
    std::vector<std::uint8_t> hash;
    return fc::argon2_decode(encoded, p, salt, hash) || fc::is_bcrypt_hash(encoded) || fc::is_scrypt_hash(encoded);
}

inline std::uint32_t bcrypt_cost(unsigned long long cost, const char* what) {
    if (cost < fc::bcrypt_min_cost || cost > fc::bcrypt_max_cost) fail(std::string(what) + ": the cost has to be from 4 to 31, not " + std::to_string(cost));
    return static_cast<std::uint32_t>(cost);
}

inline std::string bcrypt_hash(const std::string& password, unsigned long long cost) {
    const std::uint32_t c = bcrypt_cost(cost, "bcrypt_hash");
    if (password.size() > fc::bcrypt_max_password) fail("bcrypt_hash: the password is " + std::to_string(password.size()) + " bytes, but bcrypt only reads the first 72; use hash_password (Argon2id) for longer passwords");
    if (password.find('\0') != std::string::npos) fail("bcrypt_hash: the password can't contain a zero byte, because bcrypt stops reading at one");
    return crypto_guard([&] { return fc::bcrypt_hash(password, c); });
}

inline bool bcrypt_verify(const std::string& password, const std::string& encoded) {
    return crypto_guard([&] { return fc::bcrypt_verify(password, encoded); });
}

inline bool is_bcrypt_hash(const std::string& encoded) { return fc::is_bcrypt_hash(encoded); }

inline bool bcrypt_needs_rehash(const std::string& encoded, unsigned long long cost) {
    return fc::bcrypt_needs_rehash(encoded, bcrypt_cost(cost, "bcrypt_needs_rehash"));
}

inline fc::ScryptParams scrypt_settings(unsigned long long log_n, unsigned long long block_size, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length, const char* what) {
    const std::string w(what);
    if (log_n < 1 || log_n > 63) fail(w + ": log_n has to be from 1 to 63 (the cost N is 2^log_n), not " + std::to_string(log_n));
    if (block_size < 1 || block_size > 0xFFFFFFFFULL) fail(w + ": the block size (r) has to be at least 1");
    if (parallelism < 1 || parallelism > 0xFFFFFFFFULL) fail(w + ": the parallelism (p) has to be at least 1");
    if (block_size * parallelism >= (1ULL << 30)) fail(w + ": block size (r) times parallelism (p) has to be below 2^30");
    if (hash_length < 16 || hash_length > 1024) fail(w + ": the hash length has to be from 16 to 1024 bytes");
    if (salt_length < 8 || salt_length > 1024) fail(w + ": the salt length has to be from 8 to 1024 bytes");
    fc::ScryptParams p;
    p.log_n = static_cast<std::uint32_t>(log_n);
    p.block_size = static_cast<std::uint32_t>(block_size);
    p.parallelism = static_cast<std::uint32_t>(parallelism);
    p.hash_length = static_cast<std::uint32_t>(hash_length);
    p.salt_length = static_cast<std::uint32_t>(salt_length);
    return p;
}

inline std::string scrypt(const std::string& password, const std::string& salt, unsigned long long log_n, unsigned long long block_size, unsigned long long parallelism, unsigned long long length) {
    const fc::ScryptParams p = scrypt_settings(log_n, block_size, parallelism, 32, 16, "scrypt");
    if (salt.size() < 8) fail("scrypt: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    if (length < 1 || length > 0xFFFFFFFFULL) fail("scrypt: the length has to be from 1 to 4294967295 bytes");
    return crypto_guard([&] { return raw_bytes(fc::scrypt(password, salt, p.cost(), p.block_size, p.parallelism, static_cast<std::size_t>(length))); });
}

inline std::string scrypt_hash(const std::string& password, unsigned long long log_n, unsigned long long block_size, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    const fc::ScryptParams p = scrypt_settings(log_n, block_size, parallelism, hash_length, salt_length, "scrypt_hash");
    return crypto_guard([&] { return fc::scrypt_hash(password, p); });
}

inline bool scrypt_verify(const std::string& password, const std::string& encoded) {
    return crypto_guard([&] { return fc::scrypt_verify(password, encoded); });
}

inline bool is_scrypt_hash(const std::string& encoded) { return fc::is_scrypt_hash(encoded); }

inline bool scrypt_needs_rehash(const std::string& encoded, unsigned long long log_n, unsigned long long block_size, unsigned long long parallelism, unsigned long long hash_length, unsigned long long salt_length) {
    return fc::scrypt_needs_rehash(encoded, scrypt_settings(log_n, block_size, parallelism, hash_length, salt_length, "scrypt_needs_rehash"));
}

inline bool password_needs_rehash(const std::string& encoded, long long memory_kib, long long iterations, long long parallelism, long long hash_length) {
    return fc::password_needs_rehash(encoded, password_settings(memory_kib, iterations, parallelism, hash_length));
}

inline std::string argon2id(const std::string& password, const std::string& salt, long long memory_kib, long long iterations, long long parallelism, long long length) {
    if (salt.size() < 8) fail("argon2id: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    if (length < 4 || length > 0xFFFFFFFFLL) fail("argon2id: the length has to be at least 4 bytes");
    fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32);
    p.hash_length = static_cast<std::uint32_t>(length);
    return crypto_guard([&] { return raw_bytes(fc::argon2(p, password, salt)); });
}

inline std::string blake2b(const std::string& data, long long length, const std::string& key) {
    if (length < 1 || length > 64) fail("blake2b: the length has to be from 1 to 64 bytes, not " + std::to_string(length));
    if (key.size() > 64) fail("blake2b: the key can be at most 64 bytes, not " + std::to_string(key.size()));
    return raw_bytes(fc::BLAKE2b::hash(data, static_cast<std::size_t>(length), key));
}

inline std::string generate_key() { return fc::generate_key(); }

inline void check_key(const std::string& key, const char* what) {
    if (key.size() != 32) fail(std::string(what) + ": the key has to be 32 bytes, not " + std::to_string(key.size()) + "; make one with generate_key() or derive_key()");
}

inline std::string encrypt(const std::string& key, const std::string& plaintext, const std::string& associated) {
    check_key(key, "encrypt");
    return fc::encrypt(key, plaintext, associated);
}

inline bool decrypt_into(const std::string& key, const std::string& sealed, const std::string& associated, std::string& out) {
    check_key(key, "decrypt");
    return fc::decrypt(key, sealed, out, associated);
}

inline std::string derive_key(const std::string& password, const std::string& salt, long long memory_kib, long long iterations, long long parallelism) {
    if (salt.size() < 8) fail("derive_key: the salt has to be at least 8 bytes; generate_salt() makes a 16-byte one");
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32);
    return crypto_guard([&] { return fc::derive_key(password, salt, p); });
}

inline std::string encrypt_with_password(const std::string& password, const std::string& plaintext, long long memory_kib, long long iterations, long long parallelism, const std::string& associated) {
    const fc::Argon2Params p = password_settings(memory_kib, iterations, parallelism, 32);
    return crypto_guard([&] { return fc::encrypt_with_password(password, plaintext, p, associated); });
}

inline bool decrypt_with_password_into(const std::string& password, const std::string& sealed, const std::string& associated, std::string& out) {
    return crypto_guard([&] { return fc::decrypt_with_password(password, sealed, out, associated); });
}

inline bool strequal(const std::string& a, const std::string& b) { return fc::strequal(a, b); }

inline unsigned long long crc32(const std::string& s) {
    static const std::array<std::uint32_t, 256> table = [] {
        std::array<std::uint32_t, 256> t{};
        for (std::uint32_t i = 0; i < 256; ++i) {
            std::uint32_t c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1u) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    std::uint32_t c = 0xFFFFFFFFu;
    for (unsigned char ch : s) c = table[(c ^ ch) & 0xFFu] ^ (c >> 8);
    return static_cast<unsigned long long>(c ^ 0xFFFFFFFFu);
}

inline unsigned long long fnv1a64(const std::string& s) {
    std::uint64_t h = 1469598103934665603ULL;
    for (unsigned char ch : s) {
        h ^= ch;
        h *= 1099511628211ULL;
    }
    return static_cast<unsigned long long>(h);
}

inline unsigned long long adler32(const std::string& s) {
    std::uint32_t a = 1;
    std::uint32_t b = 0;
    for (unsigned char ch : s) {
        a = (a + ch) % 65521u;
        b = (b + a) % 65521u;
    }
    return static_cast<unsigned long long>((b << 16) | a);
}

class hasher {
public:
    hasher() = default;
    explicit hasher(long long algo) : m_algo(algo) {}

    static hasher make(long long algo) { return hasher(algo); }

    void update(const std::string& s) {
        switch (m_algo) {
            case 0: m_sha1.update(s); break;
            case 1: m_sha224.update(s); break;
            case 3: m_sha384.update(s); break;
            case 4: m_sha512.update(s); break;
            default: m_sha256.update(s); break;
        }
        m_count += static_cast<long long>(s.size());
    }

    std::string finish() {
        std::string out;
        switch (m_algo) {
            case 0: out = raw(m_sha1.finish()); m_sha1.reset(); break;
            case 1: out = raw(m_sha224.finish()); m_sha224.reset(); break;
            case 3: out = raw(m_sha384.finish()); m_sha384.reset(); break;
            case 4: out = raw(m_sha512.finish()); m_sha512.reset(); break;
            default: out = raw(m_sha256.finish()); m_sha256.reset(); break;
        }
        m_count = 0;
        return out;
    }

    void reset() {
        m_sha1.reset();
        m_sha224.reset();
        m_sha256.reset();
        m_sha384.reset();
        m_sha512.reset();
        m_count = 0;
    }

    long long bytes_hashed() const noexcept { return m_count; }
    long long algorithm() const noexcept { return m_algo; }

private:
    long long   m_algo  = 2;
    long long   m_count = 0;
    fc::SHA1    m_sha1;
    fc::SHA224  m_sha224;
    fc::SHA256  m_sha256;
    fc::SHA384  m_sha384;
    fc::SHA512  m_sha512;
};

class mac {
public:
    mac() = default;
    mac(long long algo, const std::string& key) : m_algo(algo), m_key(key) {}

    static mac make(long long algo, const std::string& key) { return mac(algo, key); }

    void update(const std::string& s) { m_data += s; }

    std::string finish() {
        const std::string out = hmac(m_algo, m_key, m_data);
        m_data.clear();
        return out;
    }

    void reset() { m_data.clear(); }

private:
    long long   m_algo = 2;
    std::string m_key;
    std::string m_data;
};

namespace guess {

inline constexpr double gpu_bandwidth = 1.0e12;
inline constexpr double bcrypt_cost5_per_gpu = 184000.0;
inline constexpr double cluster_gpus = 1000.0;
inline constexpr double online_per_second = 10.0;
inline constexpr double throttled_per_second = 100.0 / 3600.0;

inline double attacker_rate(long long attacker, double per_gpu) {
    switch (attacker) {
        case 0: return std::min(throttled_per_second, per_gpu);
        case 1: return std::min(online_per_second, per_gpu);
        case 3: return per_gpu * cluster_gpus;
        default: return per_gpu;
    }
}

inline double argon2_per_gpu(double memory_kib, double iterations) {
    const double bytes = std::max(1.0, memory_kib) * 1024.0 * std::max(1.0, iterations) * 2.0;
    return gpu_bandwidth / bytes;
}

inline const std::vector<std::string>& common_passwords() {
    static const std::vector<std::string> list = {
        "password", "123456", "12345678", "123456789", "1234567890", "qwerty", "qwertyuiop", "abc123", "111111", "123123",
        "letmein", "welcome", "monkey", "dragon", "iloveyou", "admin", "administrator", "login", "master", "sunshine",
        "princess", "football", "baseball", "shadow", "superman", "trustno1", "passw0rd", "p@ssw0rd", "p@ssword", "000000",
        "654321", "666666", "7777777", "121212", "starwars", "whatever", "freedom", "hello", "charlie", "secret",
        "asdfgh", "asdfghjkl", "zxcvbnm", "qazwsx", "1q2w3e4r", "1qaz2wsx", "michael", "jennifer", "computer", "internet"
    };
    return list;
}

inline std::vector<std::uint32_t> code_points(const std::string& s) {
    std::vector<std::uint32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        std::size_t n = c < 0x80 ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
        if (i + n > s.size()) n = 1;
        std::uint32_t cp = n == 1 ? c : n == 2 ? (c & 0x1Fu) : n == 3 ? (c & 0x0Fu) : (c & 0x07u);
        for (std::size_t k = 1; k < n; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3Fu);
        out.push_back(cp);
        i += n;
    }
    return out;
}

inline double entropy_bits(const std::string& password) {
    const std::vector<std::uint32_t> cps = code_points(password);
    if (cps.empty()) return 0.0;
    std::string lowered;
    for (char c : password) lowered += static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    std::string core = lowered;
    while (!core.empty() && !((core.back() >= 'a' && core.back() <= 'z'))) core.pop_back();
    const std::vector<std::string>& common = common_passwords();
    double pool = 0.0;
    bool lower = false, upper = false, digit = false, symbol = false, other = false;
    for (std::uint32_t cp : cps) {
        if (cp >= 'a' && cp <= 'z') lower = true;
        else if (cp >= 'A' && cp <= 'Z') upper = true;
        else if (cp >= '0' && cp <= '9') digit = true;
        else if (cp < 0x80) symbol = true;
        else other = true;
    }
    pool = (lower ? 26.0 : 0.0) + (upper ? 26.0 : 0.0) + (digit ? 10.0 : 0.0) + (symbol ? 33.0 : 0.0) + (other ? 100.0 : 0.0);
    const double per_char = std::log2(std::max(2.0, pool));
    if (std::find(common.begin(), common.end(), lowered) != common.end()) return std::log2(static_cast<double>(common.size())) + 1.0;
    double bits = 0.0;
    std::size_t skip = 0;
    if (core.size() >= 4 && std::find(common.begin(), common.end(), core) != common.end()) {
        bits = std::log2(static_cast<double>(common.size())) + 2.0;
        skip = code_points(core).size();
    }
    for (std::size_t i = skip; i < cps.size(); ++i) {
        if (i > 0 && cps[i] == cps[i - 1]) bits += 1.0;
        else if (i > 0 && (cps[i] == cps[i - 1] + 1 || cps[i] + 1 == cps[i - 1])) bits += 2.0;
        else bits += per_char;
    }
    return bits;
}

inline double hash_rate(long long attacker, const std::string& encoded, double fallback_memory_kib, double fallback_iterations) {
    fc::Argon2Params a;
    std::vector<std::uint8_t> salt;
    std::vector<std::uint8_t> hash;
    if (fc::argon2_decode(encoded, a, salt, hash)) return attacker_rate(attacker, argon2_per_gpu(a.memory_kib, a.iterations));
    fc::ScryptParams sp;
    if (fc::scrypt_decode(encoded, sp, salt, hash)) {
        const double bytes = 256.0 * std::max<double>(1.0, sp.block_size) * std::ldexp(1.0, static_cast<int>(sp.log_n)) * std::max<double>(1.0, sp.parallelism);
        return attacker_rate(attacker, gpu_bandwidth / bytes);
    }
    if (fc::is_bcrypt_hash(encoded) && encoded.size() > 6) {
        const std::size_t at = encoded.find('$', 1);
        if (at != std::string::npos && at + 3 <= encoded.size()) {
            const int cost = (encoded[at + 1] - '0') * 10 + (encoded[at + 2] - '0');
            return attacker_rate(attacker, bcrypt_cost5_per_gpu / std::ldexp(1.0, std::max(0, cost - 5)));
        }
    }
    return attacker_rate(attacker, argon2_per_gpu(fallback_memory_kib, fallback_iterations));
}

inline std::string plural(double n, const std::string& one, const std::string& many) {
    const long long v = std::max(1LL, static_cast<long long>(std::llround(n)));
    return std::to_string(v) + " " + (v == 1 ? one : many);
}

inline std::string plural(double n, const std::string& unit) { return plural(n, unit, unit + "s"); }

inline std::string describe(double bits, double rate) {
    if (bits <= 0.0 || rate <= 0.0) return bits <= 0.0 ? "instantly" : "forever";
    const double log10_seconds = (bits - 1.0) * std::log10(2.0) - std::log10(rate);
    if (log10_seconds < 0.0) return "less than a second";
    const double year = 365.2425 * 86400.0;
    const double log10_years = log10_seconds - std::log10(year);
    if (log10_years > std::log10(1.38e10)) {
        const double times = log10_years - std::log10(1.38e10);
        if (times < 3.0) return "about " + plural(std::pow(10.0, times), "time") + " the age of the universe";
        return "about 10^" + std::to_string(static_cast<long long>(std::floor(times))) + " times the age of the universe";
    }
    if (log10_years >= 9.0) return "about " + plural(std::pow(10.0, log10_years - 9.0), "billion year");
    if (log10_years >= 6.0) return "about " + plural(std::pow(10.0, log10_years - 6.0), "million year");
    if (log10_years >= 3.0) return "about " + plural(std::pow(10.0, log10_years - 3.0), "thousand year");
    const double seconds = std::pow(10.0, log10_seconds);
    if (seconds >= 100.0 * year) return "about " + plural(seconds / (100.0 * year), "century", "centuries");
    if (seconds >= year) return "about " + plural(seconds / year, "year");
    if (seconds >= 30.44 * 86400.0) return "about " + plural(seconds / (30.44 * 86400.0), "month");
    if (seconds >= 86400.0) return "about " + plural(seconds / 86400.0, "day");
    if (seconds >= 3600.0) return "about " + plural(seconds / 3600.0, "hour");
    if (seconds >= 60.0) return "about " + plural(seconds / 60.0, "minute");
    return "about " + plural(seconds, "second");
}

} // namespace guess

inline f128 guess_entropy_bits(const std::string& password) { return from_native<f128>(guess::entropy_bits(password)); }

inline f128 guess_charset_bits(unsigned long long length, unsigned long long set_size) {
    if (set_size < 2) return from_native<f128>(0.0);
    return from_native<f128>(static_cast<double>(length) * std::log2(static_cast<double>(set_size)));
}

inline f128 guess_rate(unsigned long long attacker, unsigned long long memory_kib, unsigned long long iterations) {
    return from_native<f128>(guess::attacker_rate(static_cast<long long>(attacker), guess::argon2_per_gpu(static_cast<double>(memory_kib), static_cast<double>(iterations))));
}

inline f128 guess_rate_for_hash(unsigned long long attacker, const std::string& encoded, unsigned long long memory_kib, unsigned long long iterations) {
    return from_native<f128>(guess::hash_rate(static_cast<long long>(attacker), encoded, static_cast<double>(memory_kib), static_cast<double>(iterations)));
}

inline f128 guess_seconds(const f128& bits, const f128& rate) {
    const double b = to_native<double>(bits);
    const double r = to_native<double>(rate);
    if (b <= 0.0) return from_native<f128>(0.0);
    if (r <= 0.0) return from_native<f128>(std::numeric_limits<double>::infinity());
    return from_native<f128>(std::exp2(b - 1.0) / r);
}

inline std::string guess_describe(const f128& bits, const f128& rate) { return guess::describe(to_native<double>(bits), to_native<double>(rate)); }

} // namespace crypt
} // namespace walnut_rt

#endif // WALNUT_CRYPTO_HPP

# crypto

`crypto` has hashes (SHA-1, the SHA-2 family and BLAKE2b), password hashing (Argon2id), encryption (XChaCha20-Poly1305), HMAC, key derivation (Argon2id, PBKDF2 and HKDF), encodings (hex, base64, base64url, base32 and URL encoding), secure random bytes, tokens and UUIDs, a constant-time comparison, and checksums. The hashing, HMAC, key derivation, encodings and randomness come from Fizmo's crypto library.

```walnut
import module.crypto
```

Everything is in the namespace `std::crypto`. Bytes are held in a `string`, which can hold any byte, including zero.

## A first example

```walnut
import module.io
import module.crypto

function main() -> int {
    std::io::println(std::crypto::sha256("abc"));
    std::io::println(std::crypto::hmac_sha256("key", "The quick brown fox jumps over the lazy dog"));
    std::io::println(std::crypto::base64_encode("hello"), " ", std::crypto::base64_decode("aGVsbG8="));
    std::io::println(std::crypto::crc32("123456789"));
    return 0;
} end function main
```

This prints:

```
ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad
f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8
aGVsbG8= hello
3421780262
```

## Hashes

`sha1(data)`, `sha224(data)`, `sha256(data)`, `sha384(data)` and `sha512(data)` give the digest as lowercase hex. The `_bytes` forms, such as `sha256_bytes(data)`, give the raw digest instead.

The `Algorithm` enum (`sha1`, `sha224`, `sha256`, `sha384`, `sha512`) picks one at run time: `hash(algorithm, data)` gives raw bytes and `hash_hex(algorithm, data)` gives hex.

A `Hasher` hashes data that arrives in pieces:

```walnut
import module.io
import module.crypto

function main() -> int {
    auto: h = std::crypto::Hasher::of(std::crypto::Algorithm::sha256);
    h.update("a");
    h.update("bc");
    std::io::println(h.bytes_hashed(), " ", h.finish_hex() == std::crypto::sha256("abc"));
    return 0;
} end function main
```

This prints `3 1`. A `Hasher` has `update(data)`, `finish()` (raw bytes), `finish_hex()`, `reset()` and `bytes_hashed()`; `finish` starts it over.

`blake2b(data, length = 64, key = "")` gives a BLAKE2b digest of `length` bytes (1 to 64) as hex, and `blake2b_bytes` the raw bytes. With a `key` (up to 64 bytes) it's a keyed hash, which works as a fast MAC. BLAKE2b is faster than SHA-256 and at least as strong.

## Passwords

Never store a password, or a plain hash of one: anyone who gets the hashes can try billions of guesses a second against SHA-256. `hash_password` uses Argon2id, which is built to be slow and to need a lot of memory, so each guess costs an attacker the same time and memory it costs you once.

```walnut
import module.io
import module.crypto

using namespace std::crypto;

function main() -> int {
    string: stored = hash_password("correct horse battery staple");
    std::io::println(stored);
    std::io::println(verify_password("correct horse battery staple", stored), " ", verify_password("guess", stored));
    return 0;
} end function main
```

This prints something like `$argon2id$v=19$m=65536,t=2,p=1$c2FsdHNhbHRzYWx0c2FsdA$...` and then `1 0`. The string holds everything needed to check the password later (a random salt, the settings and the hash), so store it as it is. It's the standard Argon2 format, so other languages' Argon2 libraries can check it too, and Walnut can check theirs.

| Function | Does |
|---|---|
| `hash_password(password, strength = Strength::interactive)` | Hashes with a new random salt, at one of the strength levels below |
| `hash_password(password, settings)` | The same with your own `PasswordSettings` |
| `verify_password(password, stored)` | Whether the password matches; compares in constant time. It also checks [bcrypt and scrypt hashes](#bcrypt-and-scrypt), so hashes brought over from another system keep working. `false` for anything that isn't a password hash |
| `password_needs_rehash(stored, strength = Strength::interactive)` (or `settings`) | Whether the hash was made with weaker settings than these, or isn't Argon2 at all (bcrypt and scrypt hashes always need it); after a successful login, hash the password again and store the new one |
| `is_password_hash(text)` | Whether `text` is a well-formed Argon2, bcrypt or scrypt hash string |
| `hash_password_with_pepper(password, pepper, strength = Strength::interactive)` (or `settings`) | Like `hash_password`, with a secret pepper mixed in as Argon2's secret key |
| `verify_password_with_pepper(password, stored, pepper)` | Checks a hash made with that pepper |
| `generate_salt(length = 16)` | `length` random bytes (8 to 1024) from the operating system, for `argon2id`, `derive_key` and `pbkdf2` |

**Making a password for someone.** `generate_password` makes a random password and hashes it in one call, so the password always comes from the operating system's secure random source (never a seeded `Generator`) and is always hashed with Argon2id and a new salt:

```walnut
import module.crypto

function main() -> int {
    auto: made = std::crypto::generate_password();
    return 0;
} end function main
```

`made.password` is the password to give to the person, and `made.hash` is what to store. With no arguments it's 16 characters from `CharSet::password()` without lookalikes, with at least one lowercase letter, uppercase letter, digit and symbol. Pass a length, a [`CharSet`](random.md#character-sets), and a `Strength` or `PasswordSettings` to change those. It's an error to ask for fewer than 8 characters. The password has to be returned, because someone needs to know it, so keep it only as long as you need to show or send it.

**Salts and peppers.** `hash_password` makes a new random salt for every hash and stores it in the result, so two people with the same password get different hashes and nothing about the salt needs handling. Where you pass a salt yourself (`argon2id`, `derive_key`, `pbkdf2`), it has to be at least 8 bytes, and `generate_salt()` makes a good 16-byte one; use a new salt for each password, never a fixed one. A pepper is a secret that isn't stored with the hashes, such as a key kept in a server's configuration, so a stolen database alone can't be attacked. It has to be at least 16 bytes (`generate_key()` makes a 32-byte one), and the same pepper is needed to check the password later: if it's lost, every hash made with it is useless. `verify_password` and `verify_password_with_pepper` refuse stored hashes whose settings are beyond 16 GiB of memory, 1024 passes or 255 lanes, so a planted hash can't make a login use all the server's memory.

**How slow.** `Strength` picks how much memory and time each hash takes. Slower is safer, but a login waits that long too:

| `Strength` | Memory | Passes | Roughly | Use it for |
|---|---|---|---|---|
| `minimum` | 19 MiB | 2 | 0.05 s | The OWASP minimum; a busy server that has to keep logins cheap |
| `interactive` (default) | 64 MiB | 2 | 0.2 s | Logins and anything a person waits for |
| `moderate` | 256 MiB | 3 | 1 s | Rarely used secrets, such as an admin account |
| `sensitive` | 1 GiB | 4 | 4 s | Keys that protect a lot, such as a password manager's master password |

The times are for one core of a typical desktop; measure on the machine that will do the work. For anything in between, start from a level and change it:

```walnut
PasswordSettings: settings = PasswordSettings::of(Strength::interactive);
settings.memory_kib = 131072;
settings.iterations = 3;
string: stored = hash_password(password, settings);
```

| `PasswordSettings` field | Means |
|---|---|
| `memory_kib` | Memory per hash in KiB (at least 8 for each lane of `parallelism`) |
| `iterations` | Passes over that memory (at least 1) |
| `parallelism` | Lanes, worked on by that many threads at once (1 to 255) |
| `hash_length` | Bytes of hash to store (16 to 1024; 32 is plenty) |
| `salt_length` | Bytes of random salt for each hash (8 to 1024; 16 is the default) |

All of the fields are `unsigned long int`.

More memory is the better way to slow down an attacker; raise `iterations` once the memory is as high as you can afford. Settings outside those ranges are a runtime error that says which one.

### How long a password takes to guess

`time_to_guess` gives a rough idea of how long an attacker would need to find a password by guessing, on average (half of all the guesses):

```walnut
GeneratedPassword: made = generate_password(16);
GuessEstimate: e = made.time_to_guess();
std::io::cout << e.describe() << "\n";

std::io::cout << time_to_guess("password123").describe() << "\n";
std::io::cout << time_to_guess(typed, Attacker::online).describe() << "\n";
```

| `Attacker` | Guesses per second |
|---|---|
| `online_throttled` | About 100 an hour: a login form that locks out or slows down after a few wrong tries |
| `online` | About 10: a login form with no limits |
| `offline_gpu` (default) | One high-end GPU working on a stolen hash |
| `offline_cluster` | A thousand of those GPUs |

For the offline attackers the speed comes from how slow the hash is: about 1 TB/s of GPU memory bandwidth divided by the memory each guess touches for Argon2id and scrypt, and about 184,000 bcrypt guesses a second at cost 5, halving with each step of cost. `GeneratedPassword::time_to_guess` reads the settings from its own hash, and `time_to_guess_hashed(password, password_hash)` does the same for any stored hash; the others assume the `Strength` you pass (`interactive` if you don't). Pass a number of guesses per second instead to use your own figure, for example 10,000,000,000 for a fast unsalted hash like SHA-256.

For a generated password the guessing space is exact: `length` characters from the set, kept in `entropy_bits`. For any other password, `password_entropy` estimates it from which kinds of characters appear (lowercase, uppercase, digits, symbols, anything beyond ASCII), counting a repeated character or one next to the previous in a run like `abc` or `321` as nearly free, and a password that is or starts with one of the most common passwords (`password`, `123456`, `qwerty`, ...) as only a few bits. It doesn't know dictionary words, names, dates or swaps like `0` for `o`, so a password built from those is weaker than it says: treat the result as an upper bound.

### bcrypt and scrypt

Use `hash_password` (Argon2id) for new passwords. bcrypt and scrypt are here for hashes made somewhere else, such as a database of users from a PHP, Node, Rails or Django site, and for systems that ask for one of them by name. `verify_password` already checks both, and `password_needs_rehash` always says yes for them, so the usual login code moves users over to Argon2id one login at a time:

```walnut
if (verify_password(password, stored)) then {
    if (password_needs_rehash(stored)) then {
        stored = hash_password(password);
    }
}
```

| Function | Does |
|---|---|
| `bcrypt_hash(password, cost = 12)` | A `$2b$` bcrypt hash with a new random salt. `cost` is from 4 to 31; each step doubles the time (12 is about 0.25 s) |
| `bcrypt_verify(password, stored)` | Checks a `$2a$`, `$2b$` or `$2y$` hash in constant time. `false` for anything else, and for costs above 20, so a planted hash can't tie up the server |
| `is_bcrypt_hash(text)` | Whether `text` is a well-formed bcrypt hash |
| `bcrypt_needs_rehash(stored, cost = 12)` | Whether the hash isn't bcrypt or has a lower cost |
| `scrypt_hash(password)`, `scrypt_hash(password, settings)` | An scrypt hash as `$scrypt$ln=17,r=8,p=1$salt$hash`, with a new random salt |
| `scrypt_verify(password, stored)` | Checks one of those in constant time. `false` for anything else, and for settings above 1 GiB of memory or 16 lanes |
| `is_scrypt_hash(text)` | Whether `text` is a well-formed scrypt hash |
| `scrypt_needs_rehash(stored)` (or `settings`) | Whether the hash isn't scrypt or was made with weaker settings |
| `scrypt(password, salt, settings, length = 32)` | `length` raw bytes of scrypt (RFC 7914), for keys made from passwords; the salt has to be at least 8 bytes |

**bcrypt only reads the first 72 bytes of a password.** Many libraries cut a longer password off without saying so, so two long passwords that start the same have the same hash. `bcrypt_hash` refuses a password over 72 bytes (or one with a zero byte, where bcrypt stops reading) with a runtime error instead. `bcrypt_verify` does cut them off the way other libraries do, so hashes they made from long passwords still match. bcrypt also uses only 4 KiB of memory, which is why graphics cards can guess bcrypt passwords far faster than Argon2id ones.

| `ScryptSettings` field | Means |
|---|---|
| `log_n` | The cost N as a power of two: N = 2^`log_n` (default 17, as OWASP recommends) |
| `block_size` | r, the block size (default 8) |
| `parallelism` | p, how many times the memory-hard part runs (default 1) |
| `hash_length` | Bytes of hash to store (16 to 1024; default 32) |
| `salt_length` | Bytes of random salt (8 to 1024; default 16) |

Each hash uses 128 × `block_size` × 2^`log_n` bytes of memory: 128 MiB with the defaults. All of the fields are `unsigned long int`.

## Encryption

`encrypt` and `decrypt` use XChaCha20-Poly1305, an authenticated cipher: besides hiding the data, it notices if a single bit was changed and refuses to decrypt it.

```walnut
import module.io
import module.crypto

using namespace std::crypto;

function main() -> int {
    string: key = generate_key();
    string: sealed = encrypt(key, "attack at dawn");
    std::io::println(decrypt(key, sealed));
    string: locked = encrypt_with_password("open sesame", "my diary");
    std::io::println(decrypt_with_password("open sesame", locked));
    return 0;
} end function main
```

| Function | Does |
|---|---|
| `generate_key()` | A new random 32-byte key |
| `encrypt(key, plaintext, associated = "")` | Encrypts with a 32-byte key. Each call picks a new random nonce, so the same message encrypts differently every time. The result is 44 bytes longer than the plaintext |
| `decrypt(key, sealed, associated = "")` | Gives the plaintext back; throws `std::errors::crypto_error` when the key or the associated data is wrong or the data was changed |
| `try_decrypt(key, sealed, plaintext, associated = "")` | The same without throwing: puts the plaintext in `plaintext` and gives whether it worked |
| `encrypt_with_password(password, plaintext, strength = Strength::interactive, associated = "")` (or `settings`) | Derives a key from the password with Argon2id and encrypts with it. The salt and the settings are stored in the result, so only the password is needed to decrypt |
| `decrypt_with_password(password, sealed, associated = "")`, `try_decrypt_with_password(password, sealed, plaintext, associated = "")` | The matching decryption; it reads the settings back from `sealed` |
| `derive_key(password, salt, strength = Strength::interactive)` (or `settings`) | A 32-byte key from a password and a salt of at least 8 bytes, for `encrypt`. The same password and salt always give the same key |
| `argon2id(password, salt, settings, length = 32)` | Raw Argon2id output of any length, for other uses of a password-derived key |
| `argon2id(password, salt, secret, settings, length = 32)` | The same with a secret key (a pepper) mixed in |

**Associated data** is something that isn't secret but belongs with the message, such as a user id or a file name. It isn't stored in the result, but decrypting needs the same value, so a message can't be moved to another user or file without being noticed.

**Keys** have to be secret and exactly 32 bytes; `generate_key()` or `derive_key()` make them. To store or send a key as text, use `to_hex` or `base64_encode`. A key can encrypt as many messages as you like, since the 24-byte random nonces never repeat in practice.

The data is laid out as `FZE1`, the 24-byte nonce, the ciphertext and a 16-byte tag; a password-sealed message adds `FZP1`, the Argon2 settings and the 16-byte salt in front, and all of it is checked by the tag.

## HMAC

`hmac(algorithm, key, data)` gives the raw HMAC and `hmac_hex(algorithm, key, data)` the hex form; `hmac_sha1`, `hmac_sha256` and `hmac_sha512` are shortcuts that give hex. `verify_hmac(algorithm, key, data, expected_hex)` checks an HMAC in constant time. A `Mac`, made with `Mac::of(algorithm, key)`, takes the data in pieces like a `Hasher`.

## Key derivation

For keys made from passwords, prefer `derive_key` or `argon2id` (see [Encryption](#encryption)), or `scrypt` (see [bcrypt and scrypt](#bcrypt-and-scrypt)): PBKDF2 can be computed cheaply on graphics cards. `pbkdf2(algorithm, password, salt, iterations, length)` derives `length` bytes from a password, with SHA-1, SHA-256 or SHA-512; `pbkdf2_sha256(password, salt, iterations, length = 32)` is the common case. The salt has to be at least 8 bytes; `generate_salt()` makes one. `hkdf(algorithm, salt, key, info, length)` and `hkdf_sha256(salt, key, info, length = 32)` are HKDF (RFC 5869), with SHA-256 or SHA-512. Asking for another algorithm throws a `std::errors::crypto_error`.

## Encodings

| Function | Does |
|---|---|
| `to_hex(data, upper = false)`, `from_hex(text)`, `is_hex(text)` | Hexadecimal |
| `base64_encode(data, pad = true)`, `base64_decode(text)` | Base64 |
| `base64url_encode(data, pad = false)`, `base64url_decode(text)` | Base64 with the URL-safe alphabet |
| `base32_encode(data, pad = true)`, `base32_decode(text)` | Base32 (RFC 4648) |
| `url_encode(text, space_as_plus = false)`, `url_decode(text, plus_as_space = false)` | Percent-encoding |

Decoding text that isn't in the right form is a runtime error that says so.

## Randomness and comparison

`random_bytes(count)` gives bytes from the operating system's secure random source. `random_token(bytes = 32)` gives that many random bytes as hex, `random_token_base64url(bytes = 32)` as base64url, and `uuid_v4()` a random UUID such as `0f8fad5b-d9cb-469f-a165-70867728950e`.

`secure_equals(a, b)` compares two strings in time that doesn't depend on where they differ, which is how secrets such as tokens and MACs should be compared. It still answers at once when the lengths differ.

`strequal(a, b)` goes further: it never stops early. It goes through every character of the longer string, notes any difference (including a difference in length) and only gives its answer at the end, so the time it takes depends only on the longer length. Use it to check a password or token typed by a user against the real one.

```walnut
import module.crypto

function main() -> int {
    bool: same = std::crypto::strequal("s3cret-token", "s3cret-token");
    bool: wrong = std::crypto::strequal("s3cret-token", "s3cret-tokem");
    bool: shorter = std::crypto::strequal("s3cret-token", "s3cret");
    return 0;
} end function main
```

Here `same` is `true`, and `wrong` and `shorter` are `false`.

## Checksums

`crc32(data)`, `adler32(data)` and `fnv1a64(data)` give fast non-cryptographic checksums as an `unsigned long int`. They catch accidental changes, not deliberate ones.

## Reference

Every public name in `crypto`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::crypto_error` (class)

Thrown for bad input: text that isn't valid hex or base64, a salt or key of the wrong length, an unsupported algorithm, or sealed data that fails its check.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `crypto_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::crypto`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `to_hex` | `(const string&: data, bool: upper = false)` | `string` | The bytes as hex, lowercase unless `upper` |
| `from_hex` | `(const string&: input)` | `string` | The bytes that hex text stands for. Throws a `crypto_error` for anything that isn't hex |
| `is_hex` | `(const string&: input)` | `bool` | Whether the text is valid hex |
| `hash` | `(Algorithm: algorithm, const string&: data)` | `string` | The raw digest of `data` with the chosen algorithm |
| `hash_hex` | `(Algorithm: algorithm, const string&: data)` | `string` | The digest of `data` as hex |
| `sha1` | `(const string&: data)` | `string` | The SHA-1 digest as hex. SHA-1 is broken for security; use it only for compatibility |
| `sha224` | `(const string&: data)` | `string` | The SHA-224 digest as hex |
| `sha256` | `(const string&: data)` | `string` | The SHA-256 digest as hex |
| `sha384` | `(const string&: data)` | `string` | The SHA-384 digest as hex |
| `sha512` | `(const string&: data)` | `string` | The SHA-512 digest as hex |
| `sha1_bytes` | `(const string&: data)` | `string` | The raw SHA-1 digest |
| `sha224_bytes` | `(const string&: data)` | `string` | The raw SHA-224 digest |
| `sha256_bytes` | `(const string&: data)` | `string` | The raw SHA-256 digest |
| `sha384_bytes` | `(const string&: data)` | `string` | The raw SHA-384 digest |
| `sha512_bytes` | `(const string&: data)` | `string` | The raw SHA-512 digest |
| `hmac` | `(Algorithm: algorithm, const string&: key, const string&: data)` | `string` | The raw HMAC of `data` with `key` |
| `hmac_hex` | `(Algorithm: algorithm, const string&: key, const string&: data)` | `string` | The HMAC as hex |
| `hmac_sha256` | `(const string&: key, const string&: data)` | `string` | The HMAC-SHA-256 as hex |
| `hmac_sha512` | `(const string&: key, const string&: data)` | `string` | The HMAC-SHA-512 as hex |
| `hmac_sha1` | `(const string&: key, const string&: data)` | `string` | The HMAC-SHA-1 as hex |
| `verify_hmac` | `(Algorithm: algorithm, const string&: key, const string&: data, const string&: expected_hex)` | `bool` | Checks an HMAC given as hex, in constant time |
| `pbkdf2` | `(Algorithm: algorithm, const string&: password, const string&: salt, unsigned long int: iterations, unsigned long int: length)` | `string` | `length` bytes derived from a password with PBKDF2 and SHA-1, SHA-256 or SHA-512. The salt has to be at least 8 bytes |
| `pbkdf2_sha256` | `(const string&: password, const string&: salt, unsigned long int: iterations, unsigned long int: length = 32)` | `string` | PBKDF2 with SHA-256 |
| `hkdf` | `(Algorithm: algorithm, const string&: salt, const string&: key, const string&: info, unsigned long int: length)` | `string` | `length` bytes from HKDF (RFC 5869) with SHA-256 or SHA-512 |
| `hkdf_sha256` | `(const string&: salt, const string&: key, const string&: info, unsigned long int: length = 32)` | `string` | HKDF with SHA-256 |
| `base64_encode` | `(const string&: data, bool: pad = true)` | `string` | The bytes as base64, padded with `=` unless `pad` is false |
| `base64_decode` | `(const string&: input)` | `string` | The bytes that base64 text stands for. Throws a `crypto_error` for invalid text |
| `base64url_encode` | `(const string&: data, bool: pad = false)` | `string` | The bytes as URL-safe base64, unpadded unless `pad` |
| `base64url_decode` | `(const string&: input)` | `string` | The bytes that URL-safe base64 text stands for |
| `base32_encode` | `(const string&: data, bool: pad = true)` | `string` | The bytes as base32, padded unless `pad` is false |
| `base32_decode` | `(const string&: input)` | `string` | The bytes that base32 text stands for |
| `url_encode` | `(const string&: input, bool: space_as_plus = false)` | `string` | Percent-encodes everything but letters, digits and `-._~`, with spaces as `+` if asked |
| `url_decode` | `(const string&: input, bool: plus_as_space = false)` | `string` | Undoes percent-encoding, with `+` as a space if asked |
| `random_bytes` | `(unsigned long int: count)` | `string` | `count` bytes from the operating system's secure random source |
| `random_token` | `(unsigned long int: bytes = 32)` | `string` | That many random bytes as hex |
| `random_token_base64url` | `(unsigned long int: bytes = 32)` | `string` | That many random bytes as base64url |
| `uuid_v4` | `()` | `string` | A random UUID such as `0f8fad5b-d9cb-469f-a165-70867728950e` |
| `secure_equals` | `(const string&: a, const string&: b)` | `bool` | Compares two strings in time that doesn't depend on where they differ. Answers at once when the lengths differ |
| `strequal` | `(const string&: a, const string&: b)` | `bool` | Compares two strings in time that depends only on the longer length, never stopping early. Use it for a typed password or token |
| `crc32` | `(const string&: data)` | `unsigned long int` | The CRC-32 checksum. Not for security |
| `fnv1a64` | `(const string&: data)` | `unsigned long int` | The 64-bit FNV-1a hash. Not for security |
| `adler32` | `(const string&: data)` | `unsigned long int` | The Adler-32 checksum. Not for security |
| `generate_salt` | `(unsigned long int: length = 16)` | `string` | `length` random bytes (8 to 1024) for `argon2id`, `derive_key` and `pbkdf2` |
| `generate_password` | `(unsigned long int: length = 16, Strength: strength = Strength::interactive)`<br>`(unsigned long int: length, const std::random::CharSet&: set, Strength: strength = Strength::interactive)`<br>`(unsigned long int: length, const std::random::CharSet&: set, const PasswordSettings&: settings)` | `GeneratedPassword` | Makes a random password from the operating system's secure source and hashes it with Argon2id. At least 8 characters |
| `password_entropy` | `(const string&: password)` | `float` | Estimated bits of guessing work for a password: how many characters, from how many kinds, less for repeats, runs and the most common passwords |
| `guess_rate` | `(Attacker: attacker, const PasswordSettings&: settings)`<br>`(Attacker: attacker = Attacker::offline_gpu, Strength: strength = Strength::interactive)` | `float` | Guesses per second an attacker can make against Argon2id hashes with those settings |
| `guess_rate_for_hash` | `(Attacker: attacker, const string&: password_hash)` | `float` | Guesses per second against a stored Argon2id, scrypt or bcrypt hash, from the settings in it |
| `estimate_guess_time` | `(const float&: entropy_bits, const float&: guesses_per_second)` | `GuessEstimate` | The average time to guess `entropy_bits` bits at that speed |
| `time_to_guess` | `(const string&: password, const float&: guesses_per_second)`<br>`(const string&: password, Attacker: attacker, const PasswordSettings&: settings)`<br>`(const string&: password, Attacker: attacker = Attacker::offline_gpu, Strength: strength = Strength::interactive)` | `GuessEstimate` | Roughly how long guessing `password` takes |
| `time_to_guess_hashed` | `(const string&: password, const string&: password_hash, Attacker: attacker = Attacker::offline_gpu)` | `GuessEstimate` | Like `time_to_guess`, with the speed taken from the settings in a stored hash |
| `default_password_set` | `()` | `std::random::CharSet` | The set `generate_password` uses by default: `CharSet::password()` without lookalikes, requiring lowercase, uppercase, digits and symbols |
| `hash_password` | `(const string&: password, const PasswordSettings&: settings)`<br>`(const string&: password, Strength: strength = Strength::interactive)` | `string` | Hashes a password with Argon2id and a new random salt, at a `Strength` or with `PasswordSettings`. The result holds everything needed to check it |
| `hash_password_with_pepper` | `(const string&: password, const string&: pepper, const PasswordSettings&: settings)`<br>`(const string&: password, const string&: pepper, Strength: strength = Strength::interactive)` | `string` | Like `hash_password`, with a secret pepper of at least 16 bytes mixed in |
| `verify_password_with_pepper` | `(const string&: password, const string&: password_hash, const string&: pepper)` | `bool` | Checks a password against a hash made with that pepper |
| `verify_password` | `(const string&: password, const string&: password_hash)` | `bool` | Checks a password against an Argon2id, bcrypt or scrypt hash, in constant time |
| `is_password_hash` | `(const string&: candidate)` | `bool` | Whether the text is an Argon2id, bcrypt or scrypt hash |
| `password_needs_rehash` | `(const string&: password_hash, const PasswordSettings&: settings)`<br>`(const string&: password_hash, Strength: strength = Strength::interactive)` | `bool` | Whether the hash was made with weaker settings than these, or isn't Argon2 at all |
| `bcrypt_hash` | `(const string&: password, unsigned long int: cost = 12)` | `string` | Hashes a password with bcrypt at `cost` (4 to 31). Throws a `crypto_error` for a password over 72 bytes |
| `bcrypt_verify` | `(const string&: password, const string&: password_hash)` | `bool` | Checks a password against a bcrypt hash (`$2a$`, `$2b$` or `$2y$`) |
| `is_bcrypt_hash` | `(const string&: candidate)` | `bool` | Whether the text is a bcrypt hash |
| `bcrypt_needs_rehash` | `(const string&: password_hash, unsigned long int: cost = 12)` | `bool` | Whether the bcrypt hash's cost is below `cost` |
| `scrypt` | `(const string&: password, const string&: salt, const ScryptSettings&: settings, unsigned long int: length = 32)` | `string` | Raw scrypt output of `length` bytes |
| `scrypt_hash` | `(const string&: password, const ScryptSettings&: settings)`<br>`(const string&: password)` | `string` | Hashes a password with scrypt and a new random salt, as `$scrypt$ln=…,r=…,p=…$salt$hash` |
| `scrypt_verify` | `(const string&: password, const string&: password_hash)` | `bool` | Checks a password against an scrypt hash |
| `is_scrypt_hash` | `(const string&: candidate)` | `bool` | Whether the text is an scrypt hash |
| `scrypt_needs_rehash` | `(const string&: password_hash, const ScryptSettings&: settings)`<br>`(const string&: password_hash)` | `bool` | Whether the scrypt hash used weaker settings than these |
| `argon2id` | `(const string&: password, const string&: salt, const PasswordSettings&: settings, unsigned long int: length = 32)`<br>`(const string&: password, const string&: salt, const string&: secret, const PasswordSettings&: settings, unsigned long int: length = 32)` | `string` | Raw Argon2id output of `length` bytes, optionally with a secret key mixed in |
| `blake2b_bytes` | `(const string&: data, unsigned long int: length = 64, const string&: key = "")` | `string` | The raw BLAKE2b digest of `length` bytes (1 to 64), keyed when `key` is given |
| `blake2b` | `(const string&: data, unsigned long int: length = 64, const string&: key = "")` | `string` | The BLAKE2b digest as hex. With a key it works as a fast MAC |
| `generate_key` | `()` | `string` | A new random 32-byte key for `encrypt` |
| `derive_key` | `(const string&: password, const string&: salt, const PasswordSettings&: settings)`<br>`(const string&: password, const string&: salt, Strength: strength = Strength::interactive)` | `string` | A 32-byte key from a password and a salt of at least 8 bytes, with Argon2id. The same inputs always give the same key |
| `encrypt` | `(const string&: key, const string&: plaintext, const string&: associated = "")` | `string` | Encrypts with a 32-byte key using XChaCha20-Poly1305 and a new random nonce. The result is 44 bytes longer than the plaintext |
| `try_decrypt` | `(const string&: key, const string&: sealed, string&: plaintext, const string&: associated = "")` | `bool` | Decrypts into `plaintext` and gives `true`, or gives `false` if the key is wrong or the data was changed |
| `decrypt` | `(const string&: key, const string&: sealed, const string&: associated = "")` | `string` | Decrypts. Throws a `crypto_error` if the key is wrong or the data was changed |
| `encrypt_with_password` | `(const string&: password, const string&: plaintext, const PasswordSettings&: settings, const string&: associated = "")`<br>`(const string&: password, const string&: plaintext, Strength: strength = Strength::interactive, const string&: associated = "")` | `string` | Derives a key from the password with Argon2id and encrypts. The salt and settings are stored in the result |
| `try_decrypt_with_password` | `(const string&: password, const string&: sealed, string&: plaintext, const string&: associated = "")` | `bool` | Decrypts password-encrypted data into `plaintext`, or gives `false` |
| `decrypt_with_password` | `(const string&: password, const string&: sealed, const string&: associated = "")` | `string` | Decrypts password-encrypted data. Throws a `crypto_error` on failure |

#### `Algorithm` (enum)

A SHA hash: `sha1`, `sha224`, `sha256`, `sha384` or `sha512` Values: `sha1`, `sha224`, `sha256`, `sha384`, `sha512`.

#### `Attacker` (enum)

Who is guessing: `online_throttled` (about 100 guesses an hour), `online` (about 10 a second), `offline_gpu` (one GPU with a stolen hash, the default) or `offline_cluster` (a thousand GPUs) Values: `online_throttled`, `online`, `offline_gpu`, `offline_cluster`.

#### `Strength` (enum)

How much memory and time a password hash takes: `minimum` (19 MiB), `interactive` (64 MiB, the default), `moderate` (256 MiB) or `sensitive` (1 GiB) Values: `minimum`, `interactive`, `moderate`, `sensitive`.

### `std::crypto::Hasher` (class)

Hashes data that arrives in pieces.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Hasher(...)` | `()` | — | A SHA-256 hasher |
| `make` (static) | `(unsigned int: algorithm)` | `Hasher` | A hasher for an algorithm given as a number. `of` is the usual way |
| `update` | `(const string&: data)` | `void` | Adds more data |
| `finish` | `()` | `string` | The raw digest of everything added, then starts over |
| `reset` | `()` | `void` | Starts over |
| `bytes_hashed` | `()` | `unsigned long int` | How many bytes have been added |
| `of` (static) | `(Algorithm: algorithm)` | `Hasher` | A hasher for `algorithm` |
| `finish_hex` | `()` | `string` | The digest as hex, then starts over |

### `std::crypto::Mac` (class)

Computes an HMAC over data that arrives in pieces.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Mac(...)` | `()` | — | An HMAC-SHA-256 with an empty key |
| `make` (static) | `(unsigned int: algorithm, const string&: key)` | `Mac` | A MAC for an algorithm given as a number. `of` is the usual way |
| `update` | `(const string&: data)` | `void` | Adds more data |
| `finish` | `()` | `string` | The raw HMAC of everything added, then starts over |
| `reset` | `()` | `void` | Starts over |
| `of` (static) | `(Algorithm: algorithm, const string&: key)` | `Mac` | A MAC for `algorithm` with `key` |
| `finish_hex` | `()` | `string` | The HMAC as hex, then starts over |

### `std::crypto::PasswordSettings` (struct)

Argon2id settings: memory, passes, lanes and lengths.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `memory_kib` (field) | | `unsigned long int` | Memory per hash in KiB |
| `iterations` (field) | | `unsigned long int` | How many passes over the memory |
| `parallelism` (field) | | `unsigned long int` | How many lanes |
| `hash_length` (field) | | `unsigned long int` | The length of the hash in bytes |
| `salt_length` (field) | | `unsigned long int` | The length of the random salt in bytes |
| `of` (static) | `(Strength: strength)` | `PasswordSettings` | The settings for a `Strength` |

### `std::crypto::GeneratedPassword` (struct)

What `generate_password` gives back.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `password` (field) | | `string` | The new password, to give to the person |
| `hash` (field) | | `string` | Its Argon2id hash, to store |
| `entropy_bits` (field) | | `float` | Bits of guessing work: `length` times log2 of the set's size |
| `time_to_guess` | `(Attacker: attacker = Attacker::offline_gpu)`<br>`(const float&: guesses_per_second)` | `GuessEstimate` | Roughly how long guessing the password takes, at the speed the settings in `hash` allow or at a speed you give |

### `std::crypto::GuessEstimate` (struct)

What `time_to_guess` gives back.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `entropy_bits` (field) | | `float` | Bits of guessing work |
| `guesses_per_second` (field) | | `float` | The attacker's speed |
| `seconds` (field) | | `float` | Average seconds to find it (half the guesses); `inf` when it's too big to hold |
| `years` | `()` | `float` | `seconds` in years |
| `describe` | `()` | `string` | The time in words: `less than a second`, `about 3 hours`, `about 2 centuries`, `about 10^9 times the age of the universe`, ... |

### `std::crypto::ScryptSettings` (struct)

scrypt settings: N as a power of two, block size, parallelism and lengths.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `log_n` (field) | | `unsigned long int` | N as a power of two; 17 means N = 131072 |
| `block_size` (field) | | `unsigned long int` | r, the block size |
| `parallelism` (field) | | `unsigned long int` | p, how many independent lanes |
| `hash_length` (field) | | `unsigned long int` | The length of the hash in bytes |
| `salt_length` (field) | | `unsigned long int` | The length of the random salt in bytes |

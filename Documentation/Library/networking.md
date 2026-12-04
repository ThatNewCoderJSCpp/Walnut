# networking

`networking` has TCP and UDP sockets, DNS lookups, URLs, an HTTP client and server, TLS connections, WebSockets, and an event loop for doing several of these at once. It is built on Fizmo's networking library.

```walnut
import module.networking
```

Everything is in the namespace `std::networking`. Byte data, such as what a socket sends and receives, is a `string`.

## A first example

This program serves HTTP and asks itself a question:

```walnut
import module.io
import module.networking

using std::networking::Request;
using std::networking::Response;

function main() -> int {
    std::networking::HttpServer: server;
    server.handle([](Request: req) -> Response {
        if (req.path() == "/hello") then {
            return Response::plain("hello, " + req.param("name"));
        }
        return Response::not_found();
    });
    server.listen("127.0.0.1", 18090);

    auto: reply = std::networking::get("http://127.0.0.1:18090/hello?name=walnut");
    std::io::println(reply.status(), " ", reply.body());
    std::io::println(std::networking::get("http://127.0.0.1:18090/elsewhere").status());
    server.close();
    return 0;
} end function main
```

This prints `200 hello, walnut`, then `404`. The client and the server share one [event loop](#the-event-loop), and a request runs the loop until its answer arrives, so one program can do both.

## HTTP requests

| Function | Does |
|---|---|
| `get(url, timeout_ms = 30000)` | A GET request |
| `head(url, timeout_ms)` | A HEAD request |
| `post(url, body, content_type = "application/x-www-form-urlencoded", timeout_ms)` | A POST |
| `post_json(url, json, timeout_ms)` | A POST with `Content-Type: application/json` |
| `put(url, body, content_type, timeout_ms)`, `patch(url, body, content_type, timeout_ms)` | PUT and PATCH |
| `remove(url, timeout_ms)` | A DELETE request |
| `request(method, url, body = "", timeout_ms)` | Any method |
| `request(url, options)` | A request described by a `RequestOptions` |
| `download(url)` | The body of a successful GET; throws a `std::errors::network_error` otherwise |

`RequestOptions` has the fields `method`, `body`, `headers`, `timeout_ms`, `follow_redirects` (`true`) and `verify_certificates` (`true`), and `header(name, value)` to add a header.

Each gives a `Response`:

| Method | Gives |
|---|---|
| `status()`, `status_text()`, `ok()` | The status code (0 when the request failed), its text, and whether it is 2xx |
| `body()`, `url()` | The body, and the final URL after any redirects |
| `header(name)`, `has_header(name)`, `header_names()` | Headers, with names matched without regard to case |
| `failed()`, `error()` | Whether the request itself failed (no connection, a timeout, a bad certificate), and why |

A failed request doesn't throw: it gives a `Response` whose `failed()` is `true`.

## HTTP servers

An `HttpServer` calls a handler for each request. The handler takes a `Request` and gives back a `Response`.

| Method | Does |
|---|---|
| `handle(handler)` | Sets the handler |
| `listen(host, port)` | Starts listening; throws when the port can't be used |
| `serve()` | Runs the event loop until it is stopped |
| `serve_for(ms)` | Runs it for a while |
| `close()`, `is_listening()` | |

`serve(host, port, handler)` does all of it in one call, and doesn't return.

A `Request` has `method()`, `target()` (the path and query, as sent), `path()`, `query()`, `param(name)` (from the query), `body()`, `version()`, `header(name)`, `has_header(name)` and `header_names()`.

A `Response` for a server is made with `Response::plain(body, status = 200)`, `Response::html(body, status)`, `Response::json(body, status)`, `Response::redirect(location, status = 302)`, `Response::not_found()` or `Response::make(status, body, content_type)`, and changed with `set_status`, `set_body`, `set_header` and `add_header`. A handler that throws sends a 500 response.

A `Request` on a server that uses a `Guard` also has `request_id()`, `client_ip()`, `tls_fingerprint()` (the JA4 hash on HTTPS), `risk()` (`"trusted"`, `"low"`, `"medium"`, `"high"` or `"blocked"`), `risk_score()`, `encrypted()`, `user()` and `guarded()`.

## Server safety

`std::networking::guard::Guard` adds safety checks to an `HttpServer`. Pass it to `use_guard` before `listen`:

```walnut
using std::networking::guard::Guard;

Guard: shield;
shield.rate_limit(5.0, 30.0);
shield.route_limit("POST", "/login", 5.0, 5.0);

std::networking::HttpServer: server;
server.use_guard(shield);
server.handle([shield](Request: req) -> Response {
    if (req.path() == "/login") then {
        const auto: check = shield.check_login(req, "ann");
        if (!check.allowed()) then {
            return Response::json("{\"error\":\"locked\"}", check.status());
        }
        return Response::json("{\"csrf\":\"" + shield.login_user(req, "ann") + "\"}");
    }
    if (!shield.authenticated(req)) then {
        return Response::json("{\"error\":\"login\"}", 401);
    }
    return Response::plain("hello " + shield.user(req));
});
server.listen("0.0.0.0", 8080);
shield.start_maintenance();
server.serve();
```

For every request, the guard:

- gives it a request ID (sent back as `X-Request-Id`)
- finds the client's IP, trusting `X-Forwarded-For` only from proxies named with `trusted_proxy`
- adds security headers (`nosniff`, frame denial, a referrer policy, CSP, HSTS on HTTPS, `Cache-Control: no-store`)
- checks the TLS fingerprint against the `User-Agent`, to spot scripts that claim to be browsers
- rate limits each IP, and each route given to `route_limit`, answering 429 with `Retry-After`
- locks out IPs that fail too often, for longer each time
- turns a thrown error into a 500 that shows only the request ID, and groups the error for `errors_json()`
- writes one access-log line when the response is sent, with passwords, tokens and cookies hidden

| Setting | Does |
|---|---|
| `rate_limit(per_second, burst)` | tokens come back at `per_second`; a client starts with, and can save up, `burst` |
| `no_rate_limit()` | turns the per-IP limit off |
| `route_limit(method, path_prefix, per_minute, burst)` | a stricter limit for one route, such as `/login` |
| `trust_proxy(on)`, `trusted_proxy(ip)` | |
| `block_bots(on)` | refuses requests whose fingerprint looks like a script |
| `block_fingerprint(ja4, label)`, `trust_fingerprint(ja4, label)` | |
| `track_failures(on)`, `access_log(on)`, `security_headers(on)`, `no_store(on)` | each is on by default |
| `content_security_policy(policy)`, `hsts(value)`, `allowed_origin(origin)`, `max_body(bytes)` | |
| `session_timeouts(idle_minutes, absolute_hours)`, `cookie_same_site(mode)`, `secure_cookies(on)` | |
| `use_logger(log)` | sends the guard's logs to a `Logger` |

### Logging in and out

| Method | Does |
|---|---|
| `check_login(req, account)` | before checking a password: a `LoginCheck` with `allowed()`, `status()`, `retry_after_ms()`, `delay_ms()` and `reason()` |
| `login_failed(req, account)` | records a wrong password |
| `login(req, user, roles)`, `login_user(req, user)` | ends any old session, starts a new one, sets the session and device cookies, and returns the CSRF token |
| `authenticated(req)`, `user(req)`, `has_role(req, role)`, `session_id(req)` | |
| `csrf_token(req)`, `csrf_ok(req)`, `same_origin(req)` | `csrf_ok` checks the `X-CSRF-Token` header |
| `new_device(req)`, `trust_device(req, label)` | whether this login came from a device the user hasn't used before |
| `logout(req, everywhere, keep_device)` | ends the session on the server, expires its cookie, and sends `Clear-Site-Data` so the browser clears cookies, local storage and session storage |
| `revoke_sessions(user)`, `session_count(user)` | |

### Other protections

`register_owner(type, lookup)` tells the guard who owns each object of a type: `lookup` takes an ID and returns its owner's user ID, or `""` when there isn't one. `can(req, type, id, action)` is then true only for the owner (or a role given to `admin_role`), so a user can't reach someone else's data by changing an ID in the URL. Answer 404 when it's false, so the IDs of other people's objects stay hidden.

`idempotent(req, body)` runs `body` once for each `Idempotency-Key` header: a retry with the same key gets the first response back, the same key with a different body gets 422, and a retry while the first is still running gets 409. Requests without the header just run.

`set_budget(metric, limit, period_seconds, warn_ratio, hard_stop)`, `budget_level(metric)` and `on_budget_alert(callback)` raise spend alerts; `on_new_error(callback)` is called the first time each kind of error is seen. `start_maintenance()` clears out old sessions and limits in the background.

### The pieces on their own

The rest of `std::networking::guard` works without a server:

| Class | Does |
|---|---|
| `RateLimiter(per_second, burst, start_tokens)`, `RateLimiter::per_minute(n, burst)` | token buckets per key; `start_tokens` defaults to `burst`: `consume(key, cost)` gives a `RateDecision`, `allow(key)` a `bool`; also `refund`, `reset` |
| `WindowLimiter(max_hits, window_seconds)` | at most `max_hits` per window: `hit(key)` |
| `FailureTracker(max_failures, window_seconds, lockout_seconds)` | `record_failure(key)` and `record_success(key)` give a `FailureStatus` with `failure_ratio()`, `locked()` and `lock_remaining_ms()` |
| `Logger` | `to_stderr()`, `to_file(path, max_bytes, files)`, `as_text()`, `set_level`, `redact(key)`, `info_with(message, fields)` with `LogFields` |
| `JobQueue(workers)` | background jobs that are checked before they're queued; see [Background jobs](#background-jobs) |
| `BudgetMonitor` | `set_budget`, `add(metric, amount)` (returns the level), `consume` (refuses past a hard stop), gauges and `on_alert` |
| `Debouncer(callback, wait_ms, leading, trailing, max_wait_ms)`, `Throttler(callback, interval_ms)` | `call()` as often as you like; `callback` runs once things go quiet, or at most once per interval |
| `KeyedLock` | `with(key, body)` runs `body` while no other thread holds the same key, so two requests can't change one record at once |
| `SqlStatement(sql)` | a parameterized query: `?` placeholders, `bind_int`, `bind_text` and the others; it refuses SQL with values pasted into it or with more than one statement |
| `hash_secret(secret)` | a SHA-256 hash, for storing API keys and tokens |

### Background jobs

A `JobQueue` runs jobs on worker threads, and checks each job before it goes into the queue:

```walnut
using std::networking::guard::JobQueue;
using std::networking::guard::JobSchema;
using std::networking::guard::FieldRule;
using std::networking::guard::Job;

JobSchema: file;
file.add("name", FieldRule::text_field().non_empty());
file.add("bytes", FieldRule::int_field().between(1, 1000000));

JobSchema: email;
email.add("to", FieldRule::text_field().format("email"));
email.add("subject", FieldRule::text_field().length(1, 200));
email.add("files", FieldRule::list_of(std::networking::guard::object_of(file)).max_items(3).optional());

JobQueue: jobs(2);
jobs.on_checked("email", email, [](Job: j) -> bool {
    return send(j.payload());
});
jobs.start();

auto: r = jobs.try_enqueue("email", "{\"to\":\"ann@\",\"subject\":\"Hi\"}", 3);
if (!r.ok()) then {
    std::io::println(r.message());
}
```

This prints `$.to: must be a valid email address`. `enqueue` makes the same checks and throws on a bad job. `try_enqueue` returns an `EnqueueResult` with `ok()`, `id()`, `duplicate()`, `problems()` and `message()`. `check(...)` reports the problems without queueing anything.

A job is refused when:

- no handler is registered for its name
- `max_attempts` isn't from 1 to 100, or is above `limit_attempts(n)`, so no job retries forever
- its delay is too long or its unique key is too long
- its payload is over 64 KB (`limit_payload`) or doesn't match its schema
- the queue is full (`limit_queue`)

`require_schemas(true)` also refuses jobs that have no schema.

| Rule | Checks |
|---|---|
| `FieldRule::text_field()`, `int_field()`, `float_field()`, `bool_field()`, `any_field()` | the type |
| `FieldRule::list_of(rule)`, `object_of(schema)` | each item, and nested fields |
| `min`, `max`, `between`, `positive` | number ranges |
| `min_length`, `max_length`, `length`, `non_empty` | text length in characters |
| `min_items`, `max_items`, `unique_items` | list sizes |
| `one_of(values)` | allowed values |
| `format(name)` | `"email"`, `"uuid"`, `"url"`, `"date"`, `"datetime"`, `"identifier"`, `"hex"`, `"base64"` or `"digits"` |
| `optional()`, `nullable()`, `allow_control_chars()` | relaxations |

Fields are required unless they're `optional()`. Fields the schema doesn't list are refused unless it has `allow_extra_fields()`. A schema also has `at_least_one_of`, `only_one_of` and `all_or_none_of` for groups of fields, and limits on `max_bytes`, `max_depth`, `max_string_length` and `max_array_items`. `JobSchema::text_payload(max_bytes)` is for plain-text payloads and `JobSchema::no_payload()` for jobs that take none. `validate(payload)` lists the problems on its own.

A handler that returns `false` or throws is retried with growing delays (`set_retry_delay(initial_ms, max_ms)`). After its last attempt, `Job` has `attempt()`, `max_attempts()` and `last_attempt()`, and the job moves to the dead-letter queue. That queue is separate, so the workers carry on with other jobs. `dead()`, `dead_ids()`, `errors_of(id)` (one per attempt) and `attempts_of(id)` show what failed. `retry_dead(id)` and `retry_all_dead()` check the payload again and requeue the job. `discard_dead(id)` and `clear_dead()` remove dead jobs. The dead-letter queue keeps 10,000 jobs (`limit_dead_letters`); past that, the oldest are dropped and counted by `dead_dropped()`. `wait_idle(ms)` waits until nothing is running or waiting to retry.

## TCP

```walnut
import module.io
import module.networking
import module.threading

function main() -> int {
    auto: listener = std::networking::TcpListener::bind("127.0.0.1", 18091);
    std::threading::Thread: client = std::threading::Thread([]() -> void {
        auto: s = std::networking::TcpStream::connect("127.0.0.1", 18091);
        s.write_line("ping");
        std::io::println("client got: ", s.read_line());
        s.close();
    });
    auto: conn = listener.accept();
    conn.write_line(conn.read_line() + " pong");
    client.join();
    conn.close();
    listener.close();
    return 0;
} end function main
```

This prints `client got: ping pong`.

A `TcpStream` is made with `TcpStream::connect(host, port, timeout_ms = 10000)`, which looks up host names and throws when it can't connect. It has:

| Method | Does |
|---|---|
| `send(data)`, `send_all(data)` | Sends some or all of `data`; `send` gives how many bytes went |
| `write_line(line)` | Sends `line` and a newline |
| `receive(max_bytes = 65536)` | What has arrived, up to `max_bytes`; an empty string means the other side closed |
| `receive_exact(count)` | Exactly `count` bytes, unless the connection ends first |
| `read_line()` | One line, without its `\n` or `\r\n` |
| `receive_all()` | Everything until the other side closes |
| `set_timeout(ms)` | A time limit for each send and receive |
| `is_open()`, `close()`, `local_address()`, `remote_address()`, `last_error()` | |

A `TcpListener` is made with `TcpListener::bind(host, port, backlog = 16)`; port 0 picks a free port, which `port()` then tells. `accept()` waits for a connection and gives its `TcpStream`.

## UDP

`UdpSocket::bind(host, port)` gives a socket that receives on that address; a plain `UdpSocket` can only send. `send_to(host, port, data)` sends a datagram, `receive_from(max_bytes = 65507)` waits for one and gives a `Datagram` with `data()`, `host()`, `port()` and `empty()`, and `broadcast(port, data)` sends to the local network. `set_timeout(ms)`, `port()`, `local_address()` and `close()` work as for TCP.

## TLS

`TlsStream::connect(host, port, verify = true, timeout_ms = 10000)` opens an encrypted connection. With `verify`, the server's certificate has to be valid for `host`. It has `send_all(data)`, `receive(max_bytes)`, `receive_all()`, `is_open()` and `close()`. HTTPS and `wss://` URLs use TLS on their own.

## WebSockets

```walnut
import module.io
import module.networking

function main() -> int {
    std::networking::WebSocketServer: echo;
    echo.handle([](std::networking::WebSocket: ws) -> void {
        ws.on_message([ws](std::networking::Message: m) -> void {
            auto: reply = ws;
            reply.send_text("echo: " + m.data());
        });
    });
    echo.listen("127.0.0.1", 18092);

    auto: ws = std::networking::WebSocket::connect("ws://127.0.0.1:18092/");
    ws.send_text("hi there");
    std::io::println(ws.receive(3000).data());
    ws.close();
    echo.close();
    return 0;
} end function main
```

This prints `echo: hi there`.

A `WebSocket` is made with `WebSocket::connect(url, timeout_ms = 30000)` (a `ws://` or `wss://` URL), or handed to a server's handler. It has:

| Method | Does |
|---|---|
| `send_text(text)`, `send_binary(data)` | Sends a message |
| `receive(timeout_ms = std::npos)` | Waits for the next message (`std::npos` waits as long as it takes). Gives a `Message` with `data()`, `is_text()`, `is_binary()` and `ok()`, which is `false` when nothing came |
| `on_message(callback)` | Calls `callback` with each `Message` instead of keeping it for `receive` |
| `close(code = 1000, reason = "")` | Closes it and waits for the other side |
| `is_open()`, `close_code()`, `close_reason()`, `error()`, `remote_address()` | |

A `WebSocketServer` has `handle(callback)`, which is called with each new connection, `listen(host, port)`, `broadcast(text)` (to every client), `client_count()`, `port()`, `serve()`, `serve_for(ms)` and `close()`.

## The event loop

HTTP, WebSockets and timers share one event loop. The blocking calls above run it while they wait, so a simple program never has to think about it. To do several things at once, start them and then run the loop:

| Function | Does |
|---|---|
| `get_async(url, callback)`, `post_async(url, body, content_type, callback)`, `request_async(url, options, callback)` | Starts a request; `callback` is called with the `Response` |
| `set_timeout(ms, callback)`, `set_interval(ms, callback)` | Calls `callback` once after `ms`, or every `ms`. Each gives a `Timer` with `cancel()` and `active()` |
| `next_tick(callback)` | Calls `callback` the next time the loop runs |
| `run()` | Runs the loop until there is nothing left to do, or `stop()` is called |
| `run_once()`, `poll()`, `run_for(ms)` | Runs one step (waiting if needed), runs what is ready without waiting, or runs for a while |
| `stop()` | Makes `run()` return |

```walnut
import module.io
import module.networking

function main() -> int {
    long int: ticks = 0;
    auto: every = std::networking::set_interval(10, [&ticks]() -> void { ticks++; });
    std::networking::set_timeout(55, [&every]() -> void { every.cancel(); });
    std::networking::run_for(100);
    std::io::println(ticks >= 4, " ", ticks <= 6);
    return 0;
} end function main
```

This prints `1 1`.

## URLs and names

`Url::parse(text)` reads a URL (throwing when it isn't one), `Url::parse_relative(text, base)` reads one relative to another, and `Url::can_parse(text)` checks without throwing. A `Url` has `href()`, `to_string()`, `origin()`, `scheme()`, `username()`, `password()`, `host()` (with the port), `hostname()`, `port()` (the default port when none is given), `path()`, `query()` (with its `?`), `fragment()` (with its `#`), `path_and_query()`, `secure()`, `param(name)`, `has_param(name)`, `params(name)` and `param_names()`. The `with_` methods give a changed copy: `with_scheme`, `with_host`, `with_port`, `with_path`, `with_query`, `with_fragment`, `with_param(name, value)` and `without_param(name)`. `Url::default_port(scheme)` gives 80 for `http`, 443 for `https` and so on.

`resolve(host)` gives every address of a host name, `resolve4` and `resolve6` just the IPv4 or IPv6 ones, and `reverse_lookup(ip)` the names of an address. `is_ipv4(text)` and `is_ipv6(text)` check an address's form. `url_encode(text)`, `url_decode(text)` and `status_text(code)` are small helpers.

## Reference

Every public name in `networking`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::network_error` (class)

Thrown when a connection fails, a host can't be resolved, a URL is malformed or a request times out.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `network_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::networking`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `resolve` | `(const string&: host)` | `std::collections::Vector<string>` | The IP addresses for a host name |
| `resolve4` | `(const string&: host)` | `std::collections::Vector<string>` | The IPv4 addresses for a host name |
| `resolve6` | `(const string&: host)` | `std::collections::Vector<string>` | The IPv6 addresses for a host name |
| `reverse_lookup` | `(const string&: ip)` | `std::collections::Vector<string>` | The host names for an IP address |
| `is_ipv4` | `(const string&: input)` | `bool` | Whether the text is an IPv4 address |
| `is_ipv6` | `(const string&: input)` | `bool` | Whether the text is an IPv6 address |
| `url_encode` | `(const string&: input)` | `string` | Percent-encodes text for a URL |
| `url_decode` | `(const string&: input)` | `string` | Undoes percent-encoding |
| `status_text` | `(unsigned long int: code)` | `string` | The reason phrase for an HTTP status, such as `"Not Found"` |
| `request` | `(const string&: url, const RequestOptions&: options)`<br>`(const string&: method, const string&: url, const string&: body = "", unsigned long int: timeout_ms = 30000)` | `Response` | Sends an HTTP request with options, or with a method, body and headers |
| `get` | `(const string&: url, unsigned long int: timeout_ms = 30000)` | `Response` | A GET request |
| `head` | `(const string&: url, unsigned long int: timeout_ms = 30000)` | `Response` | A HEAD request |
| `post` | `(const string&: url, const string&: body, const string&: content_type = "application/x-www-form-urlencoded", unsigned long int: timeout_ms = 30000)` | `Response` | A POST request with a body |
| `post_json` | `(const string&: url, const string&: json, unsigned long int: timeout_ms = 30000)` | `Response` | A POST request with a JSON body |
| `put` | `(const string&: url, const string&: body, const string&: content_type = "application/octet-stream", unsigned long int: timeout_ms = 30000)` | `Response` | A PUT request |
| `patch` | `(const string&: url, const string&: body, const string&: content_type = "application/json", unsigned long int: timeout_ms = 30000)` | `Response` | A PATCH request |
| `remove` | `(const string&: url, unsigned long int: timeout_ms = 30000)` | `Response` | A DELETE request |
| `download` | `(const string&: url)` | `string` | The body of a successful GET; throws a `network_error` otherwise |
| `request_async` | `(const string&: url, const RequestOptions&: options, function(Response) -> void: callback)` | `void` | Sends a request and calls `callback` with the response from the event loop |
| `get_async` | `(const string&: url, function(Response) -> void: callback)` | `void` | A GET request whose response goes to `callback` |
| `post_async` | `(const string&: url, const string&: body, const string&: content_type, function(Response) -> void: callback)` | `void` | A POST request whose response goes to `callback` |
| `serve` | `(const string&: host, unsigned long int: port, function(Request) -> Response: handler)` | `void` | Runs an HTTP server that answers every request with `handler`, until stopped |
| `set_timeout` | `(unsigned long int: milliseconds, function() -> void: callback)` | `Timer` | Calls `callback` once after that many milliseconds, from the event loop |
| `set_interval` | `(unsigned long int: milliseconds, function() -> void: callback)` | `Timer` | Calls `callback` every that many milliseconds |
| `next_tick` | `(function() -> void: callback)` | `void` | Calls `callback` the next time the loop runs |
| `run` | `()` | `unsigned long int` | Runs the event loop until nothing is left to do, giving how many callbacks ran |
| `run_once` | `()` | `unsigned long int` | Runs one step of the loop, waiting if needed |
| `poll` | `()` | `unsigned long int` | Runs what's ready without waiting |
| `run_for` | `(unsigned long int: milliseconds)` | `unsigned long int` | Runs the loop for a while |
| `stop` | `()` | `void` | Makes `run` return |

### `std::networking::TcpStream` (class)

A TCP connection.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TcpStream(...)` | `()` | — | No connection |
| `connect` (static) | `(const string&: host, unsigned long int: port, unsigned long int: timeout_ms = 10000)` | `TcpStream` | Connects to a host and port. Throws a `network_error` when it can't |
| `is_open` | `()` | `bool` | Whether it's connected |
| `send` | `(const string&: data)` | `unsigned long int` | Sends what it can and gives how many bytes went |
| `send_all` | `(const string&: data)` | `bool` | Sends everything; gives whether it worked |
| `receive` | `(unsigned long int: max_bytes = 65536)` | `string` | Receives up to `max_bytes`, empty when the other side closed |
| `receive_exact` | `(unsigned long int: count)` | `string` | Receives exactly `count` bytes |
| `read_line` | `()` | `string` | Receives up to a line break |
| `receive_all` | `()` | `string` | Receives until the other side closes |
| `set_timeout` | `(unsigned long int: milliseconds)` | `void` | How long receiving waits |
| `close` | `()` | `void` | Closes the connection |
| `local_address` | `()` | `string` | This end's address |
| `remote_address` | `()` | `string` | The other end's address |
| `last_error` | `()` | `string` | What went wrong last |
| `write_line` | `(const string&: line)` | `bool` | Sends a line with a line break |

### `std::networking::TcpListener` (class)

Accepts TCP connections on a port.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TcpListener(...)` | `()` | — | Not listening |
| `bind` (static) | `(const string&: host, unsigned long int: port, unsigned long int: backlog = 16)` | `TcpListener` | Listens on a host and port (0 picks a free one) |
| `accept` | `()` | `TcpStream` | Waits for the next connection |
| `port` | `()` | `unsigned long int` | The port it listens on |
| `local_address` | `()` | `string` | The address it listens on |
| `is_open` | `()` | `bool` | Whether it's listening |
| `close` | `()` | `void` | Stops listening |

### `std::networking::Datagram` (class)

One UDP message and who sent it.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Datagram(...)` | `()` | — | An empty message |
| `data` | `()` | `string` | The bytes |
| `host` | `()` | `string` | Who sent it |
| `port` | `()` | `unsigned long int` | Their port |
| `empty` | `()` | `bool` | Whether nothing arrived |

### `std::networking::UdpSocket` (class)

Sends and receives UDP messages.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `UdpSocket(...)` | `()` | — | An unbound socket |
| `bind` (static) | `(const string&: host, unsigned long int: port)` | `UdpSocket` | A socket on a host and port |
| `send_to` | `(const string&: host, unsigned long int: port, const string&: data)` | `unsigned long int` | Sends a message to a host and port |
| `receive_from` | `(unsigned long int: max_bytes = 65507)` | `Datagram` | Waits for a message |
| `broadcast` | `(unsigned long int: port, const string&: data)` | `unsigned long int` | Sends a message to every host on the network |
| `set_timeout` | `(unsigned long int: milliseconds)` | `void` | How long receiving waits |
| `port` | `()` | `unsigned long int` | Its port |
| `local_address` | `()` | `string` | Its address |
| `close` | `()` | `void` | Closes it |

### `std::networking::TlsStream` (class)

An encrypted TCP connection.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TlsStream(...)` | `()` | — | No connection |
| `connect` (static) | `(const string&: host, unsigned long int: port, bool: verify = true, unsigned long int: timeout_ms = 10000)` | `TlsStream` | Connects and does the TLS handshake, checking the certificate unless `verify` is false |
| `is_open` | `()` | `bool` | Whether it's connected |
| `send_all` | `(const string&: data)` | `bool` | Sends everything |
| `receive` | `(unsigned long int: max_bytes = 16384)` | `string` | Receives up to `max_bytes` |
| `receive_all` | `()` | `string` | Receives until the other side closes |
| `close` | `()` | `void` | Closes the connection |

### `std::networking::Url` (class)

A parsed URL, with methods to read and change its parts.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Url(...)` | `()` | — | An empty URL |
| `parse` (static) | `(const string&: input)` | `Url` | Parses a URL. Throws a `network_error` when it isn't one |
| `parse_relative` (static) | `(const string&: input, const string&: base)` | `Url` | Parses a URL relative to `base` |
| `can_parse` (static) | `(const string&: input)` | `bool` | Whether the text is a URL |
| `default_port` (static) | `(const string&: scheme)` | `unsigned long int` | The usual port for a scheme, such as 443 for `https` |
| `href` | `()` | `string` | The whole URL |
| `origin` | `()` | `string` | The scheme, host and port |
| `scheme` | `()` | `string` | The scheme, such as `"https"` |
| `username` | `()` | `string` | The user name |
| `password` | `()` | `string` | The password |
| `host` | `()` | `string` | The host and port |
| `hostname` | `()` | `string` | The host without the port |
| `port` | `()` | `unsigned long int` | The port |
| `path` | `()` | `string` | The path |
| `query` | `()` | `string` | The query, without `?` |
| `fragment` | `()` | `string` | The fragment, without `#` |
| `path_and_query` | `()` | `string` | The path and query together |
| `secure` | `()` | `bool` | Whether the scheme is encrypted |
| `param` | `(const string&: name)` | `string` | A query parameter's value |
| `has_param` | `(const string&: name)` | `bool` | Whether a query parameter is there |
| `params` | `(const string&: name)` | `std::collections::Vector<string>` | Every value of a query parameter |
| `param_names` | `()` | `std::collections::Vector<string>` | Every query parameter's name |
| `with_scheme` | `(const string&: value)` | `Url` | A copy with another scheme |
| `with_host` | `(const string&: value)` | `Url` | A copy with another host |
| `with_port` | `(unsigned long int: value)` | `Url` | A copy with another port |
| `with_path` | `(const string&: value)` | `Url` | A copy with another path |
| `with_query` | `(const string&: value)` | `Url` | A copy with another query |
| `with_fragment` | `(const string&: value)` | `Url` | A copy with another fragment |
| `with_param` | `(const string&: name, const string&: value)` | `Url` | A copy with a query parameter set |
| `without_param` | `(const string&: name)` | `Url` | A copy without a query parameter |
| `to_string` | `()` | `string` | The whole URL |

### `std::networking::Headers` (class)

HTTP headers, with names compared without case.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Headers(...)` | `()` | — | No headers |
| `set` | `(const string&: name, const string&: value)` | `void` | Sets a header, replacing others with that name |
| `add` | `(const string&: name, const string&: value)` | `void` | Adds a header, keeping others with that name |
| `get` | `(const string&: name)` | `string` | A header's value |
| `has` | `(const string&: name)` | `bool` | Whether a header is there |
| `remove` | `(const string&: name)` | `bool` | Removes a header |
| `size` | `()` | `unsigned long int` | How many headers |
| `names` | `()` | `std::collections::Vector<string>` | Every header's name |

### `std::networking::Request` (class)

An HTTP request a server received.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Request(...)` | `()` | — | An empty request |
| `method` | `()` | `string` | The method, such as `"GET"` |
| `target` | `()` | `string` | The path and query as sent |
| `path` | `()` | `string` | The path |
| `query` | `()` | `string` | The query |
| `param` | `(const string&: name)` | `string` | A query parameter |
| `body` | `()` | `string` | The body |
| `version` | `()` | `string` | The HTTP version |
| `header` | `(const string&: name)` | `string` | A header's value |
| `has_header` | `(const string&: name)` | `bool` | Whether a header is there |
| `header_names` | `()` | `std::collections::Vector<string>` | Every header's name |
| `request_id` | `()` | `string` | The guard's id for the request |
| `client_ip` | `()` | `string` | The client's address, through trusted proxies |
| `tls_fingerprint` | `()` | `string` | The client's JA4 fingerprint on HTTPS |
| `risk` | `()` | `string` | `"trusted"`, `"low"`, `"medium"`, `"high"` or `"blocked"` |
| `risk_score` | `()` | `unsigned long int` | The guard's risk score |
| `encrypted` | `()` | `bool` | Whether it came over HTTPS |
| `user` | `()` | `string` | The logged-in user, or empty |
| `guarded` | `()` | `bool` | Whether a guard checked it |

### `std::networking::Response` (class)

An HTTP response: one a client got, or one a server sends.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Response(...)` | `()` | — | An empty response |
| `make` (static) | `(unsigned long int: status, const string&: body, const string&: content_type = "text/plain; charset=utf-8")` | `Response` | A response with a status, body and content type |
| `status` | `()` | `unsigned long int` | The status code |
| `status_text` | `()` | `string` | The reason phrase |
| `body` | `()` | `string` | The body |
| `url` | `()` | `string` | The URL it came from, after redirects |
| `ok` | `()` | `bool` | Whether the status is 200 to 299 |
| `header` | `(const string&: name)` | `string` | A header's value |
| `has_header` | `(const string&: name)` | `bool` | Whether a header is there |
| `header_names` | `()` | `std::collections::Vector<string>` | Every header's name |
| `error` | `()` | `string` | Why the request failed |
| `failed` | `()` | `bool` | Whether the request failed before a response |
| `set_status` | `(unsigned long int: code)` | `void` | Sets the status |
| `set_body` | `(const string&: input)` | `void` | Sets the body |
| `set_header` | `(const string&: name, const string&: value)` | `void` | Sets a header |
| `add_header` | `(const string&: name, const string&: value)` | `void` | Adds a header |
| `plain` (static) | `(const string&: body, unsigned long int: status = 200)` | `Response` | A plain text response |
| `html` (static) | `(const string&: body, unsigned long int: status = 200)` | `Response` | An HTML response |
| `json` (static) | `(const string&: body, unsigned long int: status = 200)` | `Response` | A JSON response |
| `not_found` (static) | `()` | `Response` | A 404 response |
| `redirect` (static) | `(const string&: location, unsigned long int: status = 302)` | `Response` | A redirect to `location` |

### `std::networking::Message` (class)

One WebSocket message.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Message(...)` | `()` | — | An empty message |
| `data` | `()` | `string` | The message's bytes or text |
| `is_binary` | `()` | `bool` | Whether it's binary |
| `is_text` | `()` | `bool` | Whether it's text |
| `ok` | `()` | `bool` | Whether a message arrived |

### `std::networking::WebSocket` (class)

A WebSocket connection.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `WebSocket(...)` | `()` | — | No connection |
| `connect` (static) | `(const string&: url, unsigned long int: timeout_ms = 30000)` | `WebSocket` | Connects to a `ws://` or `wss://` URL |
| `send_text` | `(const string&: input)` | `bool` | Sends a text message |
| `send_binary` | `(const string&: data)` | `bool` | Sends a binary message |
| `receive` | `(unsigned long int: timeout_ms = std::npos)` | `Message` | Waits for the next message, or `timeout_ms` |
| `on_message` | `(function(Message) -> void: callback)` | `void` | Calls `callback` for each message from the event loop instead |
| `close` | `(unsigned long int: code = 1000, const string&: reason = "")` | `void` | Closes with a code and reason |
| `is_open` | `()` | `bool` | Whether it's connected |
| `close_code` | `()` | `unsigned long int` | The code it closed with |
| `close_reason` | `()` | `string` | The reason it closed with |
| `error` | `()` | `string` | What went wrong |
| `remote_address` | `()` | `string` | The other end's address |

### `std::networking::WebSocketServer` (class)

Accepts WebSocket connections.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `WebSocketServer(...)` | `()` | — | A server not yet listening |
| `handle` | `(function(WebSocket) -> void: on_connect)` | `void` | The function each new connection is given to |
| `listen` | `(const string&: host, unsigned long int: port)` | `void` | Starts listening on a host and port |
| `broadcast` | `(const string&: input)` | `unsigned long int` | Sends a text message to every client, giving how many |
| `client_count` | `()` | `unsigned long int` | How many clients are connected |
| `port` | `()` | `unsigned long int` | The port |
| `serve` | `()` | `void` | Serves until closed |
| `serve_for` | `(unsigned long int: milliseconds)` | `void` | Serves for a while |
| `close` | `()` | `void` | Stops the server |

### `std::networking::Timer` (class)

A pending `set_timeout` or `set_interval`, which can be cancelled.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Timer(...)` | `()` | — | No timer |
| `cancel` | `()` | `void` | Stops it from firing |
| `active` | `()` | `bool` | Whether it will still fire |

### `std::networking::guard`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `object_of` | `(const JobSchema&: fields)` | `FieldRule` | A field rule for a nested object with these fields |
| `hash_secret` | `(const string&: secret)` | `string` | A SHA-256 hash, for storing API keys and tokens |

### `std::networking::guard::LoginCheck` (class)

Whether a login attempt may go ahead, from `Guard::check_login`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `LoginCheck(...)` | `()` | — | An allowed check |
| `allowed` | `()` | `bool` | Whether to go on and check the password |
| `status` | `()` | `unsigned long int` | The status to send when not allowed |
| `retry_after_ms` | `()` | `unsigned long int` | How long until trying again |
| `delay_ms` | `()` | `unsigned long int` | How long to wait before answering, to slow guessing |
| `reason` | `()` | `string` | Why it isn't allowed |

### `std::networking::guard::LogFields` (class)

Extra fields for a structured log line.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `LogFields(...)` | `()` | — | No fields |
| `add` | `(const string&: key, const string&: value)` | `LogFields&` | Adds a text field |
| `add_int` | `(const string&: key, unsigned long int: value)` | `LogFields&` | Adds a whole-number field |
| `add_float` | `(const string&: key, short float: value)` | `LogFields&` | Adds a number field |
| `add_bool` | `(const string&: key, bool: value)` | `LogFields&` | Adds a `bool` field |
| `size` | `()` | `unsigned long int` | How many fields |

### `std::networking::guard::Logger` (class)

A structured logger with levels, redaction and rotating files.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Logger(...)` | `()`<br>`(const string&: level)` | — | A logger at `"info"`, or at a level |
| `to_stderr` | `()` | `void` | Writes to standard error |
| `to_stdout` | `()` | `void` | Writes to standard output |
| `to_file` | `(const string&: path, unsigned long int: max_bytes = 10485760, unsigned long int: files = 5)` | `void` | Writes to a file, rotating at `max_bytes` and keeping `files` old ones |
| `as_text` | `(bool: enabled = true)` | `void` | Writes readable text instead of JSON |
| `set_level` | `(const string&: level)` | `void` | The lowest level written |
| `redact` | `(const string&: key)` | `void` | Hides a field's value in every line |
| `trace` | `(const string&: message)` | `void` | Logs at trace level |
| `debug` | `(const string&: message)` | `void` | Logs at debug level |
| `info` | `(const string&: message)` | `void` | Logs at info level |
| `warn` | `(const string&: message)` | `void` | Logs at warning level |
| `error` | `(const string&: message)` | `void` | Logs at error level |
| `info_with` | `(const string&: message, const LogFields&: fields)` | `void` | Logs info with fields |
| `warn_with` | `(const string&: message, const LogFields&: fields)` | `void` | Logs a warning with fields |
| `error_with` | `(const string&: message, const LogFields&: fields)` | `void` | Logs an error with fields |
| `flush` | `()` | `void` | Writes out what's buffered |
| `new_request_id` (static) | `()` | `string` | A new random request id |

### `std::networking::guard::Guard` (class)

Protects a server: rate limits, bot blocking, sessions, CSRF, login lockouts, ownership checks, security headers and error grouping.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Guard(...)` | `()` | — | A guard with safe defaults |
| `rate_limit` | `(short float: per_second, short float: burst)` | `void` | Limits each client to `per_second` requests with bursts |
| `no_rate_limit` | `()` | `void` | Turns the overall rate limit off |
| `route_limit` | `(const string&: method, const string&: path_prefix, short float: per_minute, short float: burst)` | `void` | A separate limit for a method and path prefix |
| `trust_proxy` | `(bool: on)` | `void` | Trusts `X-Forwarded-For` from proxies |
| `trusted_proxy` | `(const string&: ip)` | `void` | Trusts one proxy's address |
| `block_bots` | `(bool: on)` | `void` | Refuses requests whose fingerprint looks like a script |
| `track_failures` | `(bool: on)` | `void` | Counts failed requests per client |
| `access_log` | `(bool: on)` | `void` | Logs every request |
| `security_headers` | `(bool: on)` | `void` | Adds the usual security headers |
| `content_security_policy` | `(const string&: policy)` | `void` | Sets the Content-Security-Policy header |
| `hsts` | `(const string&: value)` | `void` | Sets the Strict-Transport-Security header |
| `no_store` | `(bool: on)` | `void` | Tells browsers not to cache responses |
| `allowed_origin` | `(const string&: origin)` | `void` | Allows cross-origin requests from an origin |
| `max_body` | `(unsigned long int: bytes)` | `void` | The largest request body accepted |
| `session_timeouts` | `(unsigned long int: idle_minutes, unsigned long int: absolute_hours)` | `void` | How long sessions last idle and in all |
| `cookie_same_site` | `(const string&: mode)` | `void` | The cookies' SameSite mode |
| `secure_cookies` | `(bool: on)` | `void` | Marks cookies as HTTPS-only |
| `use_logger` | `(const Logger&: log)` | `void` | The logger it writes to |
| `block_fingerprint` | `(const string&: ja4, const string&: label = "")` | `void` | Refuses a JA4 fingerprint |
| `trust_fingerprint` | `(const string&: ja4, const string&: label = "")` | `void` | Trusts a JA4 fingerprint |
| `authenticated` | `(const Request&: req)` | `bool` | Whether the request has a live session |
| `user` | `(const Request&: req)` | `string` | The session's user |
| `has_role` | `(const Request&: req, const string&: role)` | `bool` | Whether the session's user has a role |
| `session_id` | `(const Request&: req)` | `string` | The session's id |
| `csrf_token` | `(const Request&: req)` | `string` | The session's CSRF token |
| `csrf_ok` | `(const Request&: req)` | `bool` | Whether the request carries the right CSRF token |
| `same_origin` | `(const Request&: req)` | `bool` | Whether the request came from the site's own pages |
| `check_login` | `(const Request&: req, const string&: account)` | `LoginCheck` | Before checking a password: whether this login may go ahead |
| `login_failed` | `(const Request&: req, const string&: account)` | `void` | Records a failed login |
| `login` | `(const Request&: req, const string&: user_id, const std::collections::Vector<string>&: roles)` | `string` | Ends any old session, starts a new one with roles, sets the cookies, and gives the CSRF token |
| `login_user` | `(const Request&: req, const string&: user_id)` | `string` | The same with no roles |
| `new_device` | `(const Request&: req)` | `bool` | Whether this login came from a device the user hasn't used before |
| `trust_device` | `(const Request&: req, const string&: label = "")` | `bool` | Remembers this device for the user |
| `logout` | `(const Request&: req, bool: everywhere = false, bool: keep_device = false)` | `void` | Ends the session, or every session of the user |
| `revoke_sessions` | `(const string&: user_id)` | `unsigned long int` | Ends every session of a user, giving how many |
| `session_count` | `(const string&: user_id)` | `unsigned long int` | How many sessions a user has |
| `register_owner` | `(const string&: type, function(string) -> string: lookup)` | `void` | Tells the guard who owns each object of a type |
| `admin_role` | `(const string&: role)` | `void` | A role that may reach every object |
| `can` | `(const Request&: req, const string&: type, const string&: id, const string&: action = "read")` | `bool` | Whether the request's user may do `action` to an object |
| `idempotent` | `(const Request&: req, function() -> Response: body)` | `Response` | Runs `body` once per `Idempotency-Key`, giving retries the first response |
| `set_budget` | `(const string&: metric, short float: limit, unsigned long int: period_seconds = 86400, short float: warn_ratio = 0.8, bool: hard_stop = false)` | `void` | A spending limit for a metric |
| `budget_level` | `(const string&: metric)` | `string` | Where a metric is against its budget |
| `on_budget_alert` | `(function(string, string, short float, short float) -> void: callback)` | `void` | Called when a budget crosses a level |
| `on_new_error` | `(function(string, string, string, unsigned long int) -> void: callback)` | `void` | Called the first time each kind of error is seen |
| `error_groups` | `()` | `unsigned long int` | How many kinds of error have been seen |
| `errors_json` | `()` | `string` | The grouped errors as JSON |
| `start_maintenance` | `()` | `void` | Clears out old sessions and limits in the background |
| `stop_maintenance` | `()` | `void` | Stops the background clean-up |
| `sweep` | `()` | `void` | Clears out old sessions and limits now |

### `std::networking::guard::RateDecision` (class)

What a rate limiter decided.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RateDecision(...)` | `()` | — | An allowed decision |
| `allowed` | `()` | `bool` | Whether the request may go ahead |
| `remaining` | `()` | `short float` | How much is left |
| `limit` | `()` | `short float` | The limit |
| `retry_after_ms` | `()` | `unsigned long int` | How long until it's allowed |
| `reset_after_ms` | `()` | `unsigned long int` | How long until it's full again |

### `std::networking::guard::RateLimiter` (class)

A token bucket per key.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RateLimiter(...)` | `()`<br>`(short float: per_second, short float: burst, short float: start_tokens = -1.0)`<br>`(float: per_second, float: burst)`<br>`(float: per_second, float: burst, float: start_tokens)` | — | No limit, or `per_second` with `burst` and starting tokens |
| `per_minute` (static) | `(short float: per_minute, short float: burst)` | `RateLimiter` | A limiter of so many per minute |
| `per_hour` (static) | `(short float: per_hour, short float: burst)` | `RateLimiter` | A limiter of so many per hour |
| `consume` | `(const string&: key, short float: cost = 1.0)` | `RateDecision` | Takes `cost` from a key's bucket |
| `peek` | `(const string&: key, short float: cost = 1.0)` | `RateDecision` | What `consume` would decide, without taking |
| `allow` | `(const string&: key)` | `bool` | Takes one and says whether it was allowed |
| `refund` | `(const string&: key, short float: amount = 1.0)` | `void` | Gives some back |
| `reset` | `(const string&: key)` | `void` | Fills a key's bucket again |
| `size` | `()` | `unsigned long int` | How many keys it tracks |
| `sweep` | `()` | `unsigned long int` | Forgets full buckets, giving how many |

### `std::networking::guard::WindowLimiter` (class)

At most so many hits per key in a time window.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `WindowLimiter(...)` | `()`<br>`(unsigned long int: limit, unsigned long int: window_seconds)` | — | No limit, or `limit` hits per `window_seconds` |
| `hit` | `(const string&: key)` | `RateDecision` | Counts a hit for a key |
| `peek` | `(const string&: key)` | `RateDecision` | What `hit` would decide, without counting |
| `count` | `(const string&: key)` | `unsigned long int` | How many hits a key has in the window |
| `reset` | `(const string&: key)` | `void` | Forgets a key's hits |

### `std::networking::guard::FailureStatus` (class)

A key's failures and lockout.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `FailureStatus(...)` | `()` | — | No failures |
| `failures` | `()` | `unsigned long int` | Recent failures |
| `successes` | `()` | `unsigned long int` | Recent successes |
| `failure_ratio` | `()` | `short float` | Failures as a share of attempts |
| `locked` | `()` | `bool` | Whether the key is locked out |
| `strikes` | `()` | `unsigned long int` | How many lockouts so far |
| `lock_remaining_ms` | `()` | `unsigned long int` | How long the lockout lasts |
| `delay_ms` | `()` | `unsigned long int` | How long to slow the next answer |

### `std::networking::guard::FailureTracker` (class)

Counts failures per key and locks keys out after too many.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `FailureTracker(...)` | `()`<br>`(unsigned long int: max_failures, unsigned long int: window_seconds, unsigned long int: lockout_seconds)` | — | Default limits, or `max_failures` in `window_seconds` before a lockout |
| `record_failure` | `(const string&: key)` | `FailureStatus` | Counts a failure |
| `record_success` | `(const string&: key, bool: forgive = false)` | `FailureStatus` | Counts a success, clearing the failures if `forgive` |
| `status` | `(const string&: key)` | `FailureStatus` | A key's status |
| `is_locked` | `(const string&: key)` | `bool` | Whether a key is locked out |
| `unlock` | `(const string&: key)` | `void` | Ends a key's lockout |
| `reset` | `(const string&: key)` | `void` | Forgets a key |

### `std::networking::guard::Job` (class)

One job a `JobQueue` handler runs.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Job(...)` | `()` | — | An empty job |
| `id` | `()` | `string` | The job's id |
| `name` | `()` | `string` | The job's name |
| `payload` | `()` | `string` | The payload |
| `attempt` | `()` | `unsigned long int` | Which attempt this is |
| `max_attempts` | `()` | `unsigned long int` | How many attempts it gets |
| `last_attempt` | `()` | `bool` | Whether this is the last attempt |
| `last_error` | `()` | `string` | Why the last attempt failed |
| `should_stop` | `()` | `bool` | Whether the queue is stopping, so the handler should finish soon |

### `std::networking::guard::FieldRule` (class)

A rule one field of a job's JSON payload must meet.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `FieldRule(...)` | `()` | — | A rule that accepts anything |
| `text_field` (static) | `()` | `FieldRule` | A text field |
| `int_field` (static) | `()` | `FieldRule` | A whole-number field |
| `float_field` (static) | `()` | `FieldRule` | A number field |
| `bool_field` (static) | `()` | `FieldRule` | A `bool` field |
| `any_field` (static) | `()` | `FieldRule` | A field of any type |
| `list_of` (static) | `(const FieldRule&: items)` | `FieldRule` | A list whose items meet `items` |
| `optional` | `()` | `FieldRule&` | May be left out |
| `required` | `()` | `FieldRule&` | Must be there |
| `nullable` | `()` | `FieldRule&` | May be `null` |
| `min` | `(short float: value)` | `FieldRule&` | At least `value` |
| `max` | `(short float: value)` | `FieldRule&` | At most `value` |
| `between` | `(short float: low, short float: high)` | `FieldRule&` | From `low` to `high` |
| `positive` | `()` | `FieldRule&` | Above 0 |
| `min_length` | `(unsigned long int: n)` | `FieldRule&` | At least `n` characters |
| `max_length` | `(unsigned long int: n)` | `FieldRule&` | At most `n` characters |
| `length` | `(unsigned long int: low, unsigned long int: high)` | `FieldRule&` | From `low` to `high` characters |
| `non_empty` | `()` | `FieldRule&` | Not empty |
| `min_items` | `(unsigned long int: n)` | `FieldRule&` | At least `n` items |
| `max_items` | `(unsigned long int: n)` | `FieldRule&` | At most `n` items |
| `unique_items` | `()` | `FieldRule&` | No repeated items |
| `allow_control_chars` | `()` | `FieldRule&` | Allows control characters in text |
| `format` | `(const string&: name)` | `FieldRule&` | A named format, such as `"email"` |
| `one_of` | `(const std::collections::Vector<string>&: values)` | `FieldRule&` | One of these values |

### `std::networking::guard::JobSchema` (class)

The fields a job's JSON payload must have.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `JobSchema(...)` | `()` | — | An empty JSON object schema |
| `text_payload` (static) | `(unsigned long int: max_bytes = 65536)` | `JobSchema` | A schema for a plain text payload |
| `no_payload` (static) | `()` | `JobSchema` | A schema for jobs with no payload |
| `add` | `(const string&: name, const FieldRule&: rule)` | `JobSchema&` | Adds a field rule |
| `allow_extra_fields` | `()` | `JobSchema&` | Allows fields it doesn't name |
| `max_bytes` | `(unsigned long int: n)` | `JobSchema&` | The largest payload |
| `max_depth` | `(unsigned long int: n)` | `JobSchema&` | The deepest nesting |
| `max_string_length` | `(unsigned long int: n)` | `JobSchema&` | The longest text |
| `max_array_items` | `(unsigned long int: n)` | `JobSchema&` | The longest list |
| `at_least_one_of` | `(const std::collections::Vector<string>&: names)` | `JobSchema&` | At least one of these fields must be there |
| `only_one_of` | `(const std::collections::Vector<string>&: names)` | `JobSchema&` | Exactly one of these fields must be there |
| `all_or_none_of` | `(const std::collections::Vector<string>&: names)` | `JobSchema&` | Either all or none of these fields |
| `validate` | `(const string&: payload)` | `std::collections::Vector<string>` | The problems with a payload, empty when it's fine |
| `accepts` | `(const string&: payload)` | `bool` | Whether a payload is fine |
| `as_field` | `()` | `FieldRule` | The schema as a field rule, for nesting |

### `std::networking::guard::EnqueueResult` (class)

What `try_enqueue` did.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `EnqueueResult(...)` | `()` | — | An empty result |
| `ok` | `()` | `bool` | Whether it was queued |
| `duplicate` | `()` | `bool` | Whether an identical job was already queued |
| `id` | `()` | `string` | The job's id |
| `problems` | `()` | `std::collections::Vector<string>` | What was wrong with it |
| `message` | `()` | `string` | A summary |

### `std::networking::guard::JobQueue` (class)

Background jobs with retries, schemas and a dead-letter list.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `JobQueue(...)` | `()`<br>`(unsigned long int: workers)` | — | A queue with one worker per core, or `workers` |
| `on` | `(const string&: name, function(Job) -> bool: handler)` | `void` | The handler for a job name; it returns whether the job succeeded |
| `on_checked` | `(const string&: name, const JobSchema&: schema, function(Job) -> bool: handler)` | `void` | A handler whose payloads must meet a schema |
| `enqueue` | `(const string&: name, const string&: payload = "", unsigned long int: max_attempts = 5, unsigned long int: delay_ms = 0, const string&: unique_key = "")` | `string` | Queues a job; throws on a bad one |
| `try_enqueue` | `(const string&: name, const string&: payload = "", unsigned long int: max_attempts = 5, unsigned long int: delay_ms = 0, const string&: unique_key = "")` | `EnqueueResult` | Queues a job and says what happened |
| `check` | `(const string&: name, const string&: payload = "", unsigned long int: max_attempts = 5, unsigned long int: delay_ms = 0, const string&: unique_key = "")` | `std::collections::Vector<string>` | Reports a job's problems without queueing it |
| `set_schema` | `(const string&: name, const JobSchema&: schema)` | `void` | The schema a job name's payloads must meet |
| `remove_schema` | `(const string&: name)` | `bool` | Removes a schema |
| `has_schema` | `(const string&: name)` | `bool` | Whether a job name has a schema |
| `limit_attempts` | `(unsigned long int: n)` | `void` | The most attempts any job gets |
| `limit_queue` | `(unsigned long int: n)` | `void` | The most jobs waiting |
| `limit_dead_letters` | `(unsigned long int: n)` | `void` | The most failed jobs kept |
| `limit_payload` | `(unsigned long int: bytes)` | `void` | The largest payload |
| `limit_delay` | `(unsigned long int: ms)` | `void` | The longest delay |
| `require_handlers` | `(bool: on)` | `void` | Refuses jobs with no handler |
| `require_schemas` | `(bool: on)` | `void` | Refuses jobs with no schema |
| `attempt_limit` | `()` | `unsigned long int` | The most attempts any job gets |
| `set_retry_delay` | `(unsigned long int: initial_ms, unsigned long int: max_ms)` | `void` | The delay before retries, doubling up to `max_ms` |
| `start` | `()` | `void` | Starts the workers |
| `stop` | `(bool: drain = false)` | `void` | Stops the workers, optionally after finishing what's queued |
| `running` | `()` | `bool` | Whether the workers are running |
| `wait_idle` | `(unsigned long int: timeout_ms)` | `bool` | Waits until nothing is queued or running |
| `cancel` | `(const string&: id)` | `bool` | Cancels a queued job |
| `retry_dead` | `(const string&: id)` | `bool` | Queues a failed job again |
| `retry_all_dead` | `()` | `unsigned long int` | Queues every failed job again |
| `discard_dead` | `(const string&: id)` | `bool` | Forgets a failed job |
| `clear_dead` | `()` | `unsigned long int` | Forgets every failed job |
| `queued` | `()` | `unsigned long int` | How many jobs are waiting |
| `dead` | `()` | `unsigned long int` | How many jobs failed for good |
| `succeeded` | `()` | `unsigned long int` | How many jobs succeeded |
| `rejected` | `()` | `unsigned long int` | How many jobs were refused |
| `dead_dropped` | `()` | `unsigned long int` | How many failed jobs were dropped over the limit |
| `errors_of` | `(const string&: id)` | `std::collections::Vector<string>` | The errors a job's attempts gave |
| `attempts_of` | `(const string&: id)` | `unsigned long int` | How many times a job has run |
| `dead_ids` | `()` | `std::collections::Vector<string>` | The ids of failed jobs |
| `state_of` | `(const string&: id)` | `string` | A job's state, such as `"queued"` or `"dead"` |

### `std::networking::guard::BudgetMonitor` (class)

Tracks spending against limits and raises alerts.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `BudgetMonitor(...)` | `()` | — | No budgets |
| `set_budget` | `(const string&: metric, short float: limit, unsigned long int: period_seconds = 86400, short float: warn_ratio = 0.8, bool: hard_stop = false, const string&: unit = "")` | `void` | A limit for a metric over a period, with a warning ratio and a hard stop |
| `add` | `(const string&: metric, short float: amount = 1.0)` | `string` | Adds to a metric and gives its level |
| `allows` | `(const string&: metric, short float: amount = 1.0)` | `bool` | Whether adding would stay under a hard stop |
| `consume` | `(const string&: metric, short float: amount = 1.0)` | `bool` | Adds if it stays under a hard stop, and says whether it did |
| `used` | `(const string&: metric)` | `short float` | How much of a metric has been used |
| `level` | `(const string&: metric)` | `string` | Where a metric is against its budget |
| `reset` | `(const string&: metric)` | `void` | Sets a metric back to 0 |
| `set_gauge_threshold` | `(const string&: metric, short float: warn, short float: critical)` | `void` | Warning and critical values for a gauge |
| `set_gauge` | `(const string&: metric, short float: value)` | `string` | Sets a gauge and gives its level |
| `on_alert` | `(function(string, string, short float, short float) -> void: callback)` | `void` | Called when a metric crosses a level |

### `std::networking::guard::Debouncer` (class)

Runs a function once calls go quiet.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Debouncer(...)` | `()`<br>`(function() -> void: callback, unsigned long int: wait_ms, bool: leading = false, bool: trailing = true, unsigned long int: max_wait_ms = 0)` | — | Nothing, or `callback` run once calls stop for `wait_ms` |
| `call` | `()` | `void` | Notes a call |
| `cancel` | `()` | `void` | Drops a pending run |
| `flush` | `()` | `void` | Runs a pending call now |
| `pending` | `()` | `bool` | Whether a run is waiting |

### `std::networking::guard::Throttler` (class)

Runs a function at most once per interval.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Throttler(...)` | `()`<br>`(function() -> void: callback, unsigned long int: interval_ms, bool: trailing = true)` | — | Nothing, or `callback` run at most once per `interval_ms` |
| `call` | `()` | `void` | Notes a call |
| `cancel` | `()` | `void` | Drops a pending run |
| `pending` | `()` | `bool` | Whether a run is waiting |

### `std::networking::guard::KeyedLock` (class)

Lets only one thread at a time work on each key.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `KeyedLock(...)` | `()` | — | No keys held |
| `with` | `(const string&: key, function() -> void: body)` | `void` | Runs `body` while no other thread holds `key` |
| `locked` | `(const string&: key)` | `bool` | Whether a key is held |

### `std::networking::guard::SqlStatement` (class)

A parameterized SQL statement that refuses values pasted into it or more than one statement.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `SqlStatement(...)` | `()`<br>`(const string&: sql)` | — | An empty statement, or SQL with `?` placeholders |
| `bind_int` | `(unsigned long int: value)` | `SqlStatement&` | Fills the next placeholder with a whole number |
| `bind_float` | `(short float: value)` | `SqlStatement&` | Fills the next placeholder with a number |
| `bind_text` | `(const string&: value)` | `SqlStatement&` | Fills the next placeholder with text |
| `bind_bool` | `(bool: value)` | `SqlStatement&` | Fills the next placeholder with a `bool` |
| `bind_null` | `()` | `SqlStatement&` | Fills the next placeholder with NULL |
| `append` | `(const string&: fragment)` | `SqlStatement&` | Adds more SQL |
| `sql` | `()` | `string` | The SQL with its placeholders |
| `placeholders` | `()` | `unsigned long int` | How many placeholders |
| `bound` | `()` | `unsigned long int` | How many are filled |
| `complete` | `()` | `bool` | Whether every placeholder is filled |
| `shape` | `()` | `string` | The SQL with the values left out, for logging |
| `debug_string` | `()` | `string` | The SQL with the values shown, for debugging |
| `identifier` (static) | `(const string&: name)` | `string` | A table or column name, quoted safely |
| `placeholders_for` (static) | `(unsigned long int: count)` | `string` | `?, ?, ?` for that many values |

### `std::networking::HttpServer` (class)

An HTTP server with a handler, optionally behind a `Guard`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `HttpServer(...)` | `()` | — | A server not yet listening |
| `handle` | `(function(Request) -> Response: handler)` | `void` | The function that answers every request |
| `listen` | `(const string&: host, unsigned long int: port)` | `void` | Starts listening on a host and port |
| `serve` | `()` | `void` | Serves until closed |
| `serve_for` | `(unsigned long int: milliseconds)` | `void` | Serves for a while |
| `close` | `()` | `void` | Stops the server |
| `is_listening` | `()` | `bool` | Whether it's listening |
| `use_guard` | `(const guard::Guard&: shield)` | `void` | Puts a `Guard` in front of the handler |

### `std::networking::RequestOptions` (struct)

Settings for `request`: method, body, headers, timeout, redirects and certificate checks.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `method` (field) | | `string` | The method |
| `body` (field) | | `string` | The body |
| `headers` (field) | | `Headers` | The headers |
| `timeout_ms` (field) | | `unsigned long int` | How long to wait |
| `follow_redirects` (field) | | `bool` | Whether to follow redirects |
| `verify_certificates` (field) | | `bool` | Whether to check HTTPS certificates |
| `header` | `(const string&: name, const string&: value)` | `RequestOptions&` | Adds a header, giving the options back so calls chain |

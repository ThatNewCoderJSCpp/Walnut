# time

`time` has durations, calendar dates, times of day, date-times with and without a UTC offset, clocks, stopwatches, timers, sleeping and waiting, formatting and parsing. It covers what C++'s `std::chrono` does (durations, clocks, `hh_mm_ss`, calendar types, `floor`/`ceil`/`round`, time zones, leap seconds), with names that say what they do. The clocks, sleeping, waiting and text formatting come from Fizmo's time library.

```walnut
import module.time
```

Everything is in the namespace `std::time`. Dates use the proleptic Gregorian calendar, and times are kept to the nanosecond.

## A first example

```walnut
import module.io
import module.time

using std::time::Date;
using std::time::DateTime;
using std::time::Weekday;

function main() -> int {
    Date: leap = Date(2024, 2, 29);
    std::io::println(leap, " is a ", std::time::weekday_name(leap.weekday()), ", day ", leap.day_of_year(), " of the year");
    std::io::println("a year later: ", leap.add_years(1));
    std::io::println("Thanksgiving 2026: ", Date::nth_weekday(2026, 11, Weekday::thursday, 4));

    auto: span = std::time::hours(26) + std::time::minutes(3) + std::time::milliseconds(1500);
    std::io::println(span, " = ", span.to_iso_string(), " = ", span.split());

    DateTime: launch = DateTime(2026, 10, 15, 14, 5, 9);
    std::io::println(launch.format("%A %d %B %Y at %I:%M %p"));
    return 0;
} end function main
```

This prints:

```
2024-02-29 is a Thursday, day 60 of the year
a year later: 2025-02-28
Thanksgiving 2026: 2026-11-26
1d 2h 3m 1.5s = P1DT2H3M1.5S = 26:03:01.5
Thursday 15 October 2026 at 02:05 PM
```

## Duration

A `Duration` is a signed 128-bit count of nanoseconds, so it reaches about 10²² years (10 sextillion) either way: more than the gap between any two `DateTime`s, so subtracting dates never overflows. It is made with the free functions `nanoseconds(n)`, `microseconds(n)`, `milliseconds(n)`, `seconds(n)`, `minutes(n)`, `hours(n)`, `days(n)` and `weeks(n)`; with `from_seconds(x)` and `from_milliseconds(x)` from a `float`; with `from_parts(h, m, s, ns)`; or with `Duration::zero()`, `max()` and `min()`.

| Method | Gives |
|---|---|
| `total_nanoseconds()`, `total_microseconds()`, `total_milliseconds()`, `total_seconds()`, `total_minutes()`, `total_hours()`, `total_days()`, `total_weeks()` | The whole number of each unit, cut toward zero |
| `as_seconds()`, `as_milliseconds()`, `as_microseconds()`, `as_minutes()`, `as_hours()`, `as_days()` | The same as a `float`, with the fraction |
| `split()` | A `HoursMinutesSeconds` (C++'s `hh_mm_ss`) with `negative`, `hours`, `minutes`, `seconds` and `nanoseconds`; its `to_string()` gives `26:03:01.5` |
| `floor_to(unit)`, `ceil_to(unit)`, `round_to(unit)` | Rounded to a multiple of `unit`, such as `seconds(1)`. `round_to` sends halves to the even multiple |
| `abs()`, `is_zero()`, `is_negative()`, `is_positive()` | |
| `ratio(o)` | `this / o` as a `float` |
| `to_string()`, `to_iso_string()` | `1d 2h 3m 1.5s` and the ISO 8601 form `P1DT2H3M1.5S` |

`+`, `-`, unary `-`, `* n`, `n *`, `* x` (a `float`), `/ n`, `%` and the comparisons all work. `a / b` of two durations is how many whole `b` fit in `a`.

## Dates

`Date(year, month, day)` checks that the date exists, and throws a `std::errors::time_error` if it doesn't. The month can also be a `Month`: `Date(2026, Month::october, 15)`.

| Written | Gives |
|---|---|
| `Date::today()`, `Date::today_local()` | Today in UTC, or in the computer's time zone |
| `Date::nth_weekday(year, month, weekday, n)` | The `n`th such weekday of the month, `n` from 1 to 5 |
| `Date::last_weekday(year, month, weekday)` | The last such weekday of the month |
| `Date::from_ordinal(year, day_of_year)` | Day `day_of_year` of the year |
| `Date::from_iso_week(year, week, weekday)` | A date from its ISO week |
| `Date::from_days(n)`, `Date::epoch()` | `n` days after 1970-01-01, and 1970-01-01 itself |
| `Date::parse(text, pattern = "%Y-%m-%d")` | A date read from text; see [Formats](#formats) |

| Method | Gives |
|---|---|
| `year()`, `month()`, `day()`, `month_enum()`, `weekday()` | The parts |
| `day_of_year()`, `quarter()`, `iso_week()` | The day number (1 to 366), the quarter (1 to 4), and an `IsoWeek` with `year`, `week` and `weekday` (`2020-W53-7`) |
| `is_leap_year()`, `days_in_month()`, `days_in_year()`, `is_weekend()` | |
| `first_of_month()`, `last_of_month()`, `first_of_year()`, `last_of_year()` | |
| `add_days(n)`, `add_weeks(n)`, `add_months(n)`, `add_years(n)` | Later (or, with a negative `n`, earlier) dates. Adding months keeps the day when it can and otherwise uses the month's last day, so January 31 plus one month is the last day of February |
| `next(weekday)`, `previous(weekday)` | The next or previous date with that weekday, never the same date |
| `days_until(other)`, `years_until(other)` | Whole days and whole years to another date |
| `days()` | Days since 1970-01-01 |
| `format(pattern)`, `to_string()` | Text; `to_string()` is `2026-10-15` |

`d + duration` and `d - duration` move by whole days, `a - b` is a `Duration`, `++d` and `--d` step a day, and dates compare as expected.

## Times of day

`TimeOfDay(hour, minute)`, `TimeOfDay(hour, minute, second)` and `TimeOfDay(hour, minute, second, nanosecond)` are a time on a 24-hour clock. `TimeOfDay::midnight()`, `noon()`, `from_nanoseconds(n)` and `parse(text, pattern = "%H:%M:%S")` make them too.

It has `hour()`, `minute()`, `second()`, `millisecond()`, `microsecond()`, `nanosecond()`, `hour12()`, `is_am()`, `is_pm()`, `since_midnight()`, `until_midnight()`, `format(pattern)` and `to_string()` (`14:05:09.123`). Adding a `Duration` wraps around midnight.

The free functions `is_am(hour)`, `is_pm(hour)`, `make12(hour)` and `make24(hour12, pm)` convert between the 24-hour and 12-hour clocks.

## Date-times

A `DateTime` is a date and a time of day, with no time zone. Times from the clock are UTC.

| Written | Gives |
|---|---|
| `DateTime(year, month, day)`, and with `hour, minute`, `hour, minute, second`, or `hour, minute, second, nanosecond` | A date-time |
| `DateTime(date, time)` | From a `Date` and a `TimeOfDay` |
| `DateTime::now()`, `DateTime::now_local()` | The current time in UTC, or in the computer's time zone |
| `DateTime::from_unix_seconds(s)`, `from_unix_milliseconds(ms)`, `from_unix_nanoseconds(ns)` | From a Unix time |
| `DateTime::from_unix(s, ns)` | From whole Unix seconds plus nanoseconds, for any date; `ns` past a second carries into `s` |
| `DateTime::parse(text, pattern = "%Y-%m-%dT%H:%M:%S")` | Read from text. When the pattern has `%z` the result is converted to UTC |
| `DateTime::from_iso_string(text)` | Read from ISO 8601, with or without fractions of a second and an offset (`Z`, `+02:00`) |

It has `date()`, `time()`, every part (`year()`, `month()`, `day()`, `weekday()`, `hour()`, `minute()`, `second()`, `millisecond()`, `nanosecond()`, `day_of_year()`), `unix_seconds()`, `unix_milliseconds()`, `unix_nanoseconds()`, `unix_subsecond_nanoseconds()`, `since_epoch()`, `add_months(n)`, `add_years(n)`, `start_of_day()`, `format(pattern)`, `to_iso_string()` (`2026-10-15T14:05:09.123Z`) and `to_string()` (`2026-10-15 14:05:09.123`). `+` and `-` with a `Duration`, `-` between two date-times, and the comparisons all work.

**Time zones.** `to_local()` treats the date-time as UTC and gives the computer's local time; `to_utc_from_local()` goes the other way. `std::time::local_utc_offset()` and `local_zone_name()` describe the computer's zone, and `local_utc_offset(when)` gives the offset at any other date-time, using the zone's history (daylight saving, and local mean time before standard time).

`local_utc_offset` gives `0` when the system can't say. To tell that apart from a real UTC zone, use `try_local_utc_offset(offset)` or `try_local_utc_offset(when, offset)`, which return `false` and leave `offset` alone in that case. On Linux and macOS the offset comes from the system's zone files and follows `TZ`. On Windows it comes from C++'s time zone database, with Windows' own (1970 to 3000 only) as a fallback.

**Range.** A `Date` or `DateTime` can be any day, before 1970 too: it counts days since 1970-01-01, negative before it, in the Gregorian calendar extended backwards (year 0 is 1 BC). `unix_nanoseconds` and `from_unix_nanoseconds` use a 128-bit count of nanoseconds, so they cover any date too. `unix_milliseconds` is a 64-bit count and reaches about 292 million years either side of 1970; `unix_seconds` reaches about 292 billion. `now()` reads the clock as seconds and nanoseconds, so it keeps working after 2262.

A `ZonedDateTime` is a UTC `DateTime` together with an offset in seconds and a zone name: `ZonedDateTime(utc, offset_seconds, "IST")`. `ZonedDateTime::now_local()` reads the computer's zone, and `ZonedDateTime::from_local(local, offset, name)` starts from a local time. It has `local()`, `offset()`, `with_offset(seconds, name)`, `offset_string()` (`+05:30`), `format(pattern)`, `to_iso_string()` (`2026-10-15T19:35:09+05:30`) and `to_string()`. Two of them are equal when they are the same instant.

**Leap seconds.** `tai_offset()` and `gps_offset()` give TAI − UTC and GPS − UTC at that moment (37 and 18 seconds since 2017), from the table of leap seconds; `to_tai()` and `to_gps()` add them, and `has_leap_second()` says whether that UTC day ended with a leap second.

## Formats

`format` and `parse` use these fields:

| Field | Means | Field | Means |
|---|---|---|---|
| `%Y` | Year (`2026`) | `%H` | Hour, 00 to 23 |
| `%y` | Year in two digits | `%I` | Hour, 01 to 12 |
| `%C` | Century | `%M` | Minute |
| `%m` | Month, 01 to 12 | `%S` | Second |
| `%d` | Day, 01 to 31 | `%L` | Milliseconds, 3 digits |
| `%e` | Day, padded with a space | `%f` | Microseconds, 6 digits |
| `%j` | Day of the year, 001 to 366 | `%N` | Nanoseconds, 9 digits |
| `%B`, `%b` | Month name (`October`, `Oct`) | `%p`, `%P` | `AM`/`PM`, `am`/`pm` |
| `%A`, `%a` | Weekday name (`Thursday`, `Thu`) | `%z`, `%:z` | UTC offset (`+0530`, `+05:30`) |
| `%u`, `%w` | Weekday number, Monday = 1 or Sunday = 0 | `%Z` | Zone name |
| `%V`, `%G` | ISO week and its year | `%s` | Unix seconds |
| `%q` | Quarter | `%F`, `%T`, `%R`, `%D` | `%Y-%m-%d`, `%H:%M:%S`, `%H:%M`, `%m/%d/%y` |
| `%%` | A `%` | `%n`, `%t` | A newline, a tab |

When parsing, `%f`, `%L` and `%N` all take any number of digits, `%z` also takes `Z`, names match without regard to case, and a space matches any number of spaces.

## Months and weekdays

`Month` is `january` to `december` and `Weekday` is `monday` to `sunday`. `month_number(m)` (1 to 12), `month_of(n)`, `month_name(m)`, `month_short_name(m)`, `weekday_number(w)` (ISO: Monday = 1), `weekday_of(n)`, `weekday_name(w)`, `weekday_short_name(w)`, `is_weekend(w)`, `next_weekday(w)` and `previous_weekday(w)` work with them. `is_leap_year(y)`, `days_in_month(y, m)`, `days_in_year(y)` and `is_valid_date(y, m, d)` work on plain numbers.

## Clocks, sleeping and timers

| Name | Does |
|---|---|
| `Instant::now()` | A reading of the steady clock, which never jumps. An `Instant` has `elapsed()` and `since(earlier)`, and `-` between two gives a `Duration` |
| `sleep(d)`, `sleep_until(instant)` | Lets other programs run for that long |
| `wait(d)` | Waits by sleeping and then spinning, for better timing than `sleep` |
| `precise_wait(d)` | Waits as exactly as the computer allows |
| `yield_now()` | Gives up the rest of this time slice |
| `measure(work)` | How long `work()` took, for a function with no arguments |

```walnut
import module.io
import module.time

function main() -> int {
    auto: watch = std::time::Stopwatch::started();
    std::time::sleep(std::time::milliseconds(20));
    auto: first = watch.lap();
    std::io::println(first.total_milliseconds() >= 20, " ", watch.laps().size());
    return 0;
} end function main
```

This prints `1 1`.

A `Stopwatch` has `start()`, `stop()` (which gives the time so far), `reset()`, `restart()`, `is_running()`, `elapsed()`, `lap()`, `laps()` and `to_string()`. `Stopwatch::started()` makes one that is already running.

A `CountdownTimer(d)` counts down from `d`: `start()`, `pause()`, `reset()`, `reset(d)`, `is_running()`, `elapsed()`, `remaining()`, `expired()`, `progress()` (0 to 1), `duration()` and `wait_until_done()`.

A `RepeatingTimer(period)` ticks every `period`: `ready()` is `true` once per period that has passed, `wait_for_next()` sleeps until the next tick, and `ticks()` and `until_next()` tell where it is. It doesn't try to catch up on ticks it missed.

A `FrameClock` is for loops that run once a frame, as in a game: call `tick()` once a frame to get the time since the last one, and use `delta()`, `delta_seconds()`, `frames()`, `fps()` (smoothed), `total()` and `limit(target_fps)`, which waits out the rest of the frame.

## Reference

Every public name in `time`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::time_error` (class)

Thrown when a date or time doesn't exist or text can't be read as one, such as `Date(2026, 2, 30)`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `time_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::time`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `is_leap_year` | `(long int: year)` | `bool` | Whether `year` has a February 29 |
| `days_in_year` | `(long int: year)` | `unsigned long int` | 365 or 366 |
| `days_in_month` | `(long int: year, unsigned long int: month)` | `unsigned long int` | How many days that month of that year has |
| `is_valid_date` | `(long int: year, unsigned long int: month, unsigned long int: day)` | `bool` | Whether the year, month (1 to 12) and day make a real date |
| `month_number` | `(Month: m)` | `unsigned long int` | The month as 1 to 12 |
| `month_of` | `(unsigned long int: number)` | `Month` | The `Month` for 1 to 12 |
| `month_name` | `(Month: m)` | `string` | The English name, such as `October` |
| `month_short_name` | `(Month: m)` | `string` | The three-letter name, such as `Oct` |
| `weekday_number` | `(Weekday: w)` | `unsigned long int` | The ISO number, Monday = 1 to Sunday = 7 |
| `weekday_of` | `(unsigned long int: iso_number)` | `Weekday` | The `Weekday` for an ISO number, 1 to 7 |
| `weekday_name` | `(Weekday: w)` | `string` | The English name, such as `Thursday` |
| `weekday_short_name` | `(Weekday: w)` | `string` | The three-letter name, such as `Thu` |
| `is_weekend` | `(Weekday: w)` | `bool` | True for Saturday and Sunday |
| `next_weekday` | `(Weekday: w)` | `Weekday` | The day after, wrapping Sunday to Monday |
| `previous_weekday` | `(Weekday: w)` | `Weekday` | The day before, wrapping Monday to Sunday |
| `is_am` | `(unsigned long int: hour)` | `bool` | True for hours 0 to 11 |
| `is_pm` | `(unsigned long int: hour)` | `bool` | True for hours 12 to 23 |
| `make12` | `(unsigned long int: hour)` | `unsigned long int` | A 24-hour clock hour on the 12-hour clock, 1 to 12 |
| `make24` | `(unsigned long int: hour12, bool: pm)` | `unsigned long int` | A 12-hour clock hour and AM/PM on the 24-hour clock |
| `operator*` | `(long int: k, const Duration&: d)` | `Duration` | `k * d`, the duration `k` times over |
| `nanoseconds` | `(long long int: count)` | `Duration` | A duration of `count` nanoseconds |
| `microseconds` | `(long int: count)` | `Duration` | A duration of `count` microseconds |
| `milliseconds` | `(long int: count)` | `Duration` | A duration of `count` milliseconds |
| `seconds` | `(long int: count)` | `Duration` | A duration of `count` seconds |
| `minutes` | `(long int: count)` | `Duration` | A duration of `count` minutes |
| `hours` | `(long int: count)` | `Duration` | A duration of `count` hours |
| `days` | `(long int: count)` | `Duration` | A duration of `count` 24-hour days |
| `weeks` | `(long int: count)` | `Duration` | A duration of `count` weeks |
| `from_seconds` | `(float: count)` | `Duration` | A duration from a `float` number of seconds, with the fraction |
| `from_milliseconds` | `(float: count)` | `Duration` | A duration from a `float` number of milliseconds, with the fraction |
| `from_parts` | `(unsigned long int: h, unsigned long int: m, unsigned long int: s, unsigned long int: ns = 0)` | `Duration` | A duration of `h` hours, `m` minutes, `s` seconds and `ns` nanoseconds |
| `local_utc_offset` | `()`<br>`(const DateTime&: when)` | `Duration` | How far the computer's time zone is ahead of UTC right now |
| `try_local_utc_offset` | `(const DateTime&: when, Duration&: offset)`<br>`(Duration&: offset)` | `bool` | Sets `offset` to the local offset from UTC (now, or at `when`); `false` if the system can't tell |
| `local_zone_name` | `()` | `string` | The computer's time zone abbreviation right now, such as `CST` |
| `sleep` | `(const Duration&: d)` | `bool` | Lets other programs run for `d`. Gives whether the sleep worked |
| `sleep_until` | `(const Instant&: deadline)` | `bool` | Sleeps until the steady clock reaches `deadline` |
| `wait` | `(const Duration&: d)` | `bool` | Waits for `d` by sleeping and then spinning, more exactly than `sleep` |
| `precise_wait` | `(const Duration&: d)` | `bool` | Waits for `d` as exactly as the computer allows, spinning for the last part |
| `yield_now` | `()` | `void` | Gives up the rest of this thread's time slice |
| `measure` | `(function() -> void: work)` | `Duration` | How long `work()` took to run |

#### `Month` (enum)

The twelve months Values: `january`, `february`, `march`, `april`, `may`, `june`, `july`, `august`, `september`, `october`, `november`, `december`.

#### `Weekday` (enum)

The seven days of the week, Monday first as in ISO 8601 Values: `monday`, `tuesday`, `wednesday`, `thursday`, `friday`, `saturday`, `sunday`.

### `std::time::HoursMinutesSeconds` (struct)

A duration split into hours, minutes, seconds and nanoseconds, like C++'s `hh_mm_ss`. `Duration::split()` makes one.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `negative` (field) | | `bool` | Whether the duration was negative |
| `hours` (field) | | `unsigned long long int` | Whole hours, not limited to 24 |
| `minutes` (field) | | `unsigned long int` | Minutes, 0 to 59 |
| `seconds` (field) | | `unsigned long int` | Seconds, 0 to 59 |
| `nanoseconds` (field) | | `unsigned long int` | The rest, in nanoseconds |
| `to_string` | `()` | `string` | Text such as `26:03:01.5`, with a leading `-` when negative |

### `std::time::Duration` (struct)

A signed 128-bit count of nanoseconds, reaching about 10²² years either way.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `nanos` (field) | | `long long int` | The length in nanoseconds |
| `Duration(...)` | `()`<br>`(long long int: total_nanoseconds)` | — | A zero duration, or one of `total_nanoseconds` |
| `zero` (static) | `()` | `Duration` | The zero duration |
| `max` (static) | `()` | `Duration` | The longest duration |
| `min` (static) | `()` | `Duration` | The most negative duration |
| `total_nanoseconds` | `()` | `long long int` | The length in nanoseconds |
| `total_microseconds` | `()` | `long long int` | Whole microseconds, cut toward zero |
| `total_milliseconds` | `()` | `long long int` | Whole milliseconds, cut toward zero |
| `total_seconds` | `()` | `long long int` | Whole seconds, cut toward zero |
| `total_minutes` | `()` | `long long int` | Whole minutes, cut toward zero |
| `total_hours` | `()` | `long long int` | Whole hours, cut toward zero |
| `total_days` | `()` | `long long int` | Whole days, cut toward zero |
| `total_weeks` | `()` | `long long int` | Whole weeks, cut toward zero |
| `as_seconds` | `()` | `float` | Seconds as a `float`, with the fraction |
| `as_milliseconds` | `()` | `float` | Milliseconds as a `float`, with the fraction |
| `as_microseconds` | `()` | `float` | Microseconds as a `float`, with the fraction |
| `as_minutes` | `()` | `float` | Minutes as a `float`, with the fraction |
| `as_hours` | `()` | `float` | Hours as a `float`, with the fraction |
| `as_days` | `()` | `float` | Days as a `float`, with the fraction |
| `is_zero` | `()` | `bool` | True for a zero length |
| `is_negative` | `()` | `bool` | True below zero |
| `is_positive` | `()` | `bool` | True above zero |
| `abs` | `()` | `Duration` | The same length without the sign |
| `floor_to` | `(const Duration&: unit)` | `Duration` | Rounded down to a multiple of `unit`, such as `seconds(1)` |
| `ceil_to` | `(const Duration&: unit)` | `Duration` | Rounded up to a multiple of `unit` |
| `round_to` | `(const Duration&: unit)` | `Duration` | Rounded to the nearest multiple of `unit`, halves going to the even multiple |
| `split` | `()` | `HoursMinutesSeconds` | The duration as a `HoursMinutesSeconds` |
| `operator+` | `(const Duration&: o)` | `Duration` | The sum of two durations |
| `operator-` | `(const Duration&: o)`<br>`()` | `Duration` | The difference of two durations, or the negated duration |
| `operator*` | `(long int: k)`<br>`(float: k)` | `Duration` | The duration `k` times over; with a `float`, rounded to the nanosecond |
| `operator/` | `(long int: k)`<br>`(const Duration&: o)` | `Duration`<br>`long long int` | Divided by `k`, or how many whole `o` fit in this duration |
| `operator%` | `(const Duration&: o)` | `Duration` | What is left after taking out every whole `o` |
| `ratio` | `(const Duration&: o)` | `float` | This duration divided by `o`, as a `float` |
| `operator+=` | `(const Duration&: o)` | `Duration&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Duration&: o)` | `Duration&` | `a -= b` is `a = a - b` |
| `operator*=` | `(long int: k)` | `Duration&` | `a *= b` is `a = a * b` |
| `operator/=` | `(long int: k)` | `Duration&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Duration&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Duration&: o)` | `bool` | True when the two differ |
| `operator<` | `(const Duration&: o)` | `bool` | True when this one comes before the other |
| `operator<=` | `(const Duration&: o)` | `bool` | True when this one comes before the other or equals it |
| `operator>` | `(const Duration&: o)` | `bool` | True when this one comes after the other |
| `operator>=` | `(const Duration&: o)` | `bool` | True when this one comes after the other or equals it |
| `to_string` | `()` | `string` | Text such as `1d 2h 3m 1.5s` |
| `to_iso_string` | `()` | `string` | ISO 8601 text such as `P1DT2H3M1.5S` |

### `std::time::IsoWeek` (struct)

A date as an ISO 8601 week: the week-based year, the week (1 to 53) and the weekday.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `year` (field) | | `long int` | The ISO week-based year, which can differ from the calendar year near January 1 |
| `week` (field) | | `unsigned long int` | The week, 1 to 53 |
| `weekday` (field) | | `Weekday` | The day of that week |
| `to_string` | `()` | `string` | Text such as `2020-W53-7` |

### `std::time::Date` (struct)

A day on the proleptic Gregorian calendar, kept as days since 1970-01-01.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `days_since_epoch` (field) | | `long int` | Days since 1970-01-01, negative before it |
| `Date(...)` | `()`<br>`(long int: year, unsigned long int: month, unsigned long int: day)`<br>`(long int: year, Month: month, unsigned long int: day)` | — | 1970-01-01, or the given year, month (1 to 12 or a `Month`) and day. Throws a `time_error` if the date doesn't exist |
| `from_days` (static) | `(long int: days)` | `Date` | The date `days` days after 1970-01-01 |
| `epoch` (static) | `()` | `Date` | 1970-01-01 |
| `today` (static) | `()` | `Date` | Today in UTC |
| `today_local` (static) | `()` | `Date` | Today in the computer's time zone |
| `nth_weekday` (static) | `(long int: year, unsigned long int: month, Weekday: weekday, unsigned long int: n)` | `Date` | The `n`th such weekday of the month, `n` from 1 to 5, such as the fourth Thursday of November |
| `last_weekday` (static) | `(long int: year, unsigned long int: month, Weekday: weekday)` | `Date` | The last such weekday of the month |
| `from_ordinal` (static) | `(long int: year, unsigned long int: day_of_year)` | `Date` | Day `day_of_year` of the year, 1 to 366 |
| `from_iso_week` (static) | `(long int: year, unsigned long int: week, Weekday: weekday)` | `Date` | The date with that ISO week-based year, week and weekday |
| `parse` (static) | `(const string&: input, const string&: pattern = "%Y-%m-%d")` | `Date` | A date read from text with a pattern; see [Formats](#formats). Throws a `time_error` when the text doesn't fit |
| `days` | `()` | `long int` | Days since 1970-01-01 |
| `year` | `()` | `long int` | The year |
| `month` | `()` | `unsigned long int` | The month, 1 to 12 |
| `month_enum` | `()` | `Month` | The month as a `Month` |
| `day` | `()` | `unsigned long int` | The day of the month, 1 to 31 |
| `weekday` | `()` | `Weekday` | The day of the week |
| `day_of_year` | `()` | `unsigned long int` | The day number in its year, 1 to 366 |
| `quarter` | `()` | `unsigned long int` | The quarter, 1 to 4 |
| `iso_week` | `()` | `IsoWeek` | The date's ISO week |
| `is_leap_year` | `()` | `bool` | Whether the date's year is a leap year |
| `days_in_month` | `()` | `unsigned long int` | How many days the date's month has |
| `days_in_year` | `()` | `unsigned long int` | How many days the date's year has |
| `is_weekend` | `()` | `bool` | True on Saturday and Sunday |
| `first_of_month` | `()` | `Date` | The 1st of the same month |
| `last_of_month` | `()` | `Date` | The last day of the same month |
| `first_of_year` | `()` | `Date` | January 1 of the same year |
| `last_of_year` | `()` | `Date` | December 31 of the same year |
| `add_days` | `(long int: count)` | `Date` | The date `count` days later, or earlier for a negative `count` |
| `add_weeks` | `(long int: count)` | `Date` | The date `count` weeks later or earlier |
| `add_months` | `(long int: count)` | `Date` | The date `count` months later or earlier, keeping the day when it can and otherwise using the month's last day |
| `add_years` | `(long int: count)` | `Date` | The date `count` years later or earlier, with February 29 becoming February 28 in other years |
| `next` | `(Weekday: target)` | `Date` | The next date with that weekday, never this date itself |
| `previous` | `(Weekday: target)` | `Date` | The previous date with that weekday, never this date itself |
| `days_until` | `(const Date&: other)` | `long int` | Days from this date to `other`, negative if `other` is earlier |
| `years_until` | `(const Date&: other)` | `long int` | Whole years from this date to `other`, counting a year only once its anniversary has been reached |
| `operator+` | `(const Duration&: d)` | `Date` | The date moved later by the whole days in `d` |
| `operator-` | `(const Duration&: d)`<br>`(const Date&: o)` | `Date`<br>`Duration` | The date moved earlier by the whole days in `d`, or the time between two dates |
| `operator++` | `()` | `Date&` | Steps to the next day |
| `operator--` | `()` | `Date&` | Steps to the previous day |
| `operator==` | `(const Date&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Date&: o)` | `bool` | True when the two differ |
| `operator<` | `(const Date&: o)` | `bool` | True when this one comes before the other |
| `operator<=` | `(const Date&: o)` | `bool` | True when this one comes before the other or equals it |
| `operator>` | `(const Date&: o)` | `bool` | True when this one comes after the other |
| `operator>=` | `(const Date&: o)` | `bool` | True when this one comes after the other or equals it |
| `format` | `(const string&: pattern)` | `string` | The date as text with a pattern; see [Formats](#formats) |
| `to_string` | `()` | `string` | Text such as `2026-10-15` |

### `std::time::TimeOfDay` (struct)

A time on a 24-hour clock, to the nanosecond.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `nanos_since_midnight` (field) | | `unsigned long int` | Nanoseconds since midnight |
| `TimeOfDay(...)` | `()`<br>`(unsigned long int: hour, unsigned long int: minute)`<br>`(unsigned long int: hour, unsigned long int: minute, unsigned long int: second)`<br>`(unsigned long int: hour, unsigned long int: minute, unsigned long int: second, unsigned long int: nanosecond)` | — | Midnight, or the given hour (0 to 23), minute, second and nanosecond. Throws a `time_error` when a part is out of range |
| `from_nanoseconds` (static) | `(long int: nanos)` | `TimeOfDay` | The time `nanos` after midnight, wrapping around each day |
| `midnight` (static) | `()` | `TimeOfDay` | 00:00 |
| `noon` (static) | `()` | `TimeOfDay` | 12:00 |
| `parse` (static) | `(const string&: input, const string&: pattern = "%H:%M:%S")` | `TimeOfDay` | A time read from text with a pattern; see [Formats](#formats) |
| `hour` | `()` | `unsigned long int` | The hour, 0 to 23 |
| `minute` | `()` | `unsigned long int` | The minute, 0 to 59 |
| `second` | `()` | `unsigned long int` | The second, 0 to 59 |
| `millisecond` | `()` | `unsigned long int` | The milliseconds within the second |
| `microsecond` | `()` | `unsigned long int` | The microseconds within the second |
| `nanosecond` | `()` | `unsigned long int` | The nanoseconds within the second |
| `hour12` | `()` | `unsigned long int` | The hour on the 12-hour clock, 1 to 12 |
| `is_am` | `()` | `bool` | True before noon |
| `is_pm` | `()` | `bool` | True from noon on |
| `since_midnight` | `()` | `Duration` | The time since midnight |
| `until_midnight` | `()` | `Duration` | The time left until the next midnight |
| `operator+` | `(const Duration&: d)` | `TimeOfDay` | The time `d` later, wrapping around midnight |
| `operator-` | `(const Duration&: d)`<br>`(const TimeOfDay&: o)` | `TimeOfDay`<br>`Duration` | The time `d` earlier, wrapping around midnight, or the time between two times of day |
| `operator==` | `(const TimeOfDay&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const TimeOfDay&: o)` | `bool` | True when the two differ |
| `operator<` | `(const TimeOfDay&: o)` | `bool` | True when this one comes before the other |
| `operator<=` | `(const TimeOfDay&: o)` | `bool` | True when this one comes before the other or equals it |
| `operator>` | `(const TimeOfDay&: o)` | `bool` | True when this one comes after the other |
| `operator>=` | `(const TimeOfDay&: o)` | `bool` | True when this one comes after the other or equals it |
| `format` | `(const string&: pattern)` | `string` | The time as text with a pattern; see [Formats](#formats) |
| `to_string` | `()` | `string` | Text such as `14:05:09.123` |

### `std::time::DateTime` (struct)

A date and a time of day with no time zone. Times from the clock are UTC.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `day_count` (field) | | `long int` | Days since 1970-01-01 |
| `nanos_of_day` (field) | | `unsigned long int` | Nanoseconds since midnight |
| `DateTime(...)` | `()`<br>`(const Date&: date, const TimeOfDay&: time = TimeOfDay())`<br>`(long int: year, unsigned long int: month, unsigned long int: day)`<br>`(long int: year, unsigned long int: month, unsigned long int: day, unsigned long int: hour, unsigned long int: minute)`<br>`(long int: year, unsigned long int: month, unsigned long int: day, unsigned long int: hour, unsigned long int: minute, unsigned long int: second)`<br>`(long int: year, unsigned long int: month, unsigned long int: day, unsigned long int: hour, unsigned long int: minute, unsigned long int: second, unsigned long int: nanosecond)` | — | 1970-01-01 00:00, a `Date` and a `TimeOfDay`, or the year, month, day and optionally hour, minute, second and nanosecond |
| `from_unix_nanoseconds` (static) | `(long long int: nanos)` | `DateTime` | The date-time `nanos` nanoseconds after 1970-01-01 00:00 UTC |
| `from_unix_seconds` (static) | `(long int: seconds)` | `DateTime` | The date-time from Unix seconds |
| `from_unix_milliseconds` (static) | `(long int: millis)` | `DateTime` | The date-time from Unix milliseconds |
| `from_unix` (static) | `(long int: seconds, unsigned long int: nanoseconds)` | `DateTime` | The date-time `seconds` plus `nanoseconds` after 1970-01-01 00:00 UTC, for any date |
| `now` (static) | `()` | `DateTime` | The current time in UTC |
| `now_local` (static) | `()` | `DateTime` | The current time in the computer's time zone |
| `epoch` (static) | `()` | `DateTime` | 1970-01-01 00:00 |
| `parse` (static) | `(const string&: input, const string&: pattern = "%Y-%m-%dT%H:%M:%S")` | `DateTime` | A date-time read from text with a pattern; see [Formats](#formats). With `%z` the result is converted to UTC |
| `from_iso_string` (static) | `(const string&: input)` | `DateTime` | A date-time read from ISO 8601, with or without fractions of a second and an offset (`Z`, `+02:00`), converted to UTC |
| `date` | `()` | `Date` | The date part |
| `time` | `()` | `TimeOfDay` | The time-of-day part |
| `year` | `()` | `long int` | The year |
| `month` | `()` | `unsigned long int` | The month, 1 to 12 |
| `day` | `()` | `unsigned long int` | The day of the month |
| `weekday` | `()` | `Weekday` | The day of the week |
| `hour` | `()` | `unsigned long int` | The hour, 0 to 23 |
| `minute` | `()` | `unsigned long int` | The minute |
| `second` | `()` | `unsigned long int` | The second |
| `millisecond` | `()` | `unsigned long int` | The milliseconds within the second |
| `nanosecond` | `()` | `unsigned long int` | The nanoseconds within the second |
| `day_of_year` | `()` | `unsigned long int` | The day number in its year, 1 to 366 |
| `unix_seconds` | `()` | `long int` | Whole seconds since 1970-01-01 00:00 UTC |
| `unix_milliseconds` | `()` | `long int` | Milliseconds since 1970-01-01 00:00 UTC |
| `unix_nanoseconds` | `()` | `long long int` | Nanoseconds since 1970-01-01 00:00 UTC |
| `unix_subsecond_nanoseconds` | `()` | `unsigned long int` | The nanoseconds past the whole second, to go with `unix_seconds()` |
| `since_epoch` | `()` | `Duration` | The time since 1970-01-01 00:00 as a `Duration` |
| `add_months` | `(long int: count)` | `DateTime` | The same time `count` months later or earlier, with the day clamped like `Date::add_months` |
| `add_years` | `(long int: count)` | `DateTime` | The same time `count` years later or earlier |
| `start_of_day` | `()` | `DateTime` | Midnight of the same day |
| `to_local` | `()` | `DateTime` | Treats this as UTC and gives the computer's local time |
| `to_utc_from_local` | `()` | `DateTime` | Treats this as the computer's local time and gives UTC |
| `tai_offset` | `()` | `Duration` | TAI − UTC at this moment, from the table of leap seconds (37 seconds since 2017) |
| `gps_offset` | `()` | `Duration` | GPS − UTC at this moment (18 seconds since 2017) |
| `to_tai` | `()` | `DateTime` | The same moment on TAI |
| `to_gps` | `()` | `DateTime` | The same moment on GPS time |
| `has_leap_second` | `()` | `bool` | Whether this UTC day ended with a leap second |
| `operator+` | `(const Duration&: d)` | `DateTime` | The date-time `d` later |
| `operator-` | `(const Duration&: d)`<br>`(const DateTime&: o)` | `DateTime`<br>`Duration` | The date-time `d` earlier, or the time between two date-times |
| `operator+=` | `(const Duration&: d)` | `DateTime&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Duration&: d)` | `DateTime&` | `a -= b` is `a = a - b` |
| `operator==` | `(const DateTime&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const DateTime&: o)` | `bool` | True when the two differ |
| `operator<` | `(const DateTime&: o)` | `bool` | True when this one comes before the other |
| `operator<=` | `(const DateTime&: o)` | `bool` | True when this one comes before the other or equals it |
| `operator>` | `(const DateTime&: o)` | `bool` | True when this one comes after the other |
| `operator>=` | `(const DateTime&: o)` | `bool` | True when this one comes after the other or equals it |
| `format` | `(const string&: pattern, long int: offset_seconds = 0, const string&: zone = "UTC")` | `string` | The date-time as text with a pattern, with an optional offset and zone name for `%z` and `%Z`; see [Formats](#formats) |
| `to_iso_string` | `()` | `string` | ISO 8601 text such as `2026-10-15T14:05:09.123Z` |
| `to_string` | `()` | `string` | Text such as `2026-10-15 14:05:09.123` |

### `std::time::ZonedDateTime` (struct)

A UTC `DateTime` together with an offset in seconds and a zone name.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `utc` (field) | | `DateTime` | The moment, in UTC |
| `offset_seconds` (field) | | `long int` | How far the zone is ahead of UTC, in seconds |
| `zone` (field) | | `string` | The zone's name, such as `IST` |
| `ZonedDateTime(...)` | `()`<br>`(const DateTime&: utc_time, long int: offset, const string&: zone_name = "")` | — | A UTC moment with an offset and an optional zone name |
| `now_local` (static) | `()` | `ZonedDateTime` | The current time in the computer's time zone |
| `from_local` (static) | `(const DateTime&: local_time, long int: offset, const string&: zone_name = "")` | `ZonedDateTime` | Starts from a local time and its offset, working out the UTC moment |
| `local` | `()` | `DateTime` | The local date-time in this zone |
| `offset` | `()` | `Duration` | The offset as a `Duration` |
| `with_offset` | `(long int: offset, const string&: zone_name = "")` | `ZonedDateTime` | The same moment seen in another zone |
| `offset_string` | `()` | `string` | The offset as text such as `+05:30` |
| `format` | `(const string&: pattern)` | `string` | The local time as text with a pattern; see [Formats](#formats) |
| `to_iso_string` | `()` | `string` | ISO 8601 text with the offset, such as `2026-10-15T19:35:09+05:30` |
| `to_string` | `()` | `string` | The local time as text with its offset and zone name |
| `operator==` | `(const ZonedDateTime&: o)` | `bool` | True when both are the same moment, whatever their zones |
| `operator<` | `(const ZonedDateTime&: o)` | `bool` | True when this moment is earlier |

### `std::time::Instant` (struct)

A reading of the steady clock, which never jumps. Only differences between two are meaningful.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ticks` (field) | | `long long int` | The steady clock reading, in nanoseconds |
| `now` (static) | `()` | `Instant` | The steady clock's current reading |
| `elapsed` | `()` | `Duration` | The time since this reading |
| `since` | `(const Instant&: earlier)` | `Duration` | The time from `earlier` to this reading |
| `operator+` | `(const Duration&: d)` | `Instant` | The reading `d` later |
| `operator-` | `(const Duration&: d)`<br>`(const Instant&: o)` | `Instant`<br>`Duration` | The reading `d` earlier, or the time between two readings |
| `operator==` | `(const Instant&: o)` | `bool` | True when the two are equal |
| `operator<` | `(const Instant&: o)` | `bool` | True when this one comes before the other |
| `operator<=` | `(const Instant&: o)` | `bool` | True when this one comes before the other or equals it |
| `operator>` | `(const Instant&: o)` | `bool` | True when this one comes after the other |
| `operator>=` | `(const Instant&: o)` | `bool` | True when this one comes after the other or equals it |

### `std::time::Stopwatch` (class)

Measures elapsed time with start, stop and laps.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Stopwatch(...)` | `()` | — | A stopped stopwatch at zero |
| `started` (static) | `()` | `Stopwatch` | A stopwatch that is already running |
| `start` | `()` | `void` | Starts or resumes timing |
| `stop` | `()` | `Duration` | Stops timing and gives the time so far |
| `reset` | `()` | `void` | Stops and goes back to zero, forgetting the laps |
| `restart` | `()` | `Duration` | Gives the time so far, then starts again from zero |
| `is_running` | `()` | `bool` | Whether it is timing |
| `elapsed` | `()` | `Duration` | The total time it has been running |
| `lap` | `()` | `Duration` | The time since the last lap (or the start), which is also added to `laps()` |
| `laps` | `()` | `const std::collections::Vector<Duration>&` | Every lap so far |
| `to_string` | `()` | `string` | The elapsed time as text |

### `std::time::CountdownTimer` (class)

Counts down from a set duration.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `CountdownTimer(...)` | `()`<br>`(const Duration&: total)` | — | A timer of length zero, or of `total` |
| `start` | `()` | `void` | Starts or resumes counting down |
| `pause` | `()` | `void` | Stops counting down, keeping what's left |
| `reset` | `()`<br>`(const Duration&: total)` | `void` | Stops and goes back to the full length, or to a new length `total` |
| `is_running` | `()` | `bool` | Whether it is counting down |
| `elapsed` | `()` | `Duration` | How much of the length has passed |
| `remaining` | `()` | `Duration` | How much is left, never below zero |
| `expired` | `()` | `bool` | True once nothing is left |
| `progress` | `()` | `float` | How much has passed, from 0 to 1 |
| `duration` | `()` | `Duration` | The full length |
| `wait_until_done` | `()` | `void` | Sleeps until it expires |

### `std::time::RepeatingTimer` (class)

Ticks once every period.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `RepeatingTimer(...)` | `(const Duration&: every)` | — | A timer that ticks every `every`, starting now |
| `ready` | `()` | `bool` | True once for each period that has passed since the last tick it reported. Missed ticks aren't made up |
| `wait_for_next` | `()` | `void` | Sleeps until the next tick |
| `ticks` | `()` | `unsigned long int` | How many ticks it has reported |
| `until_next` | `()` | `Duration` | The time left until the next tick |

### `std::time::FrameClock` (class)

Times a loop that runs once a frame, as in a game.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `FrameClock(...)` | `()` | — | A clock starting now |
| `tick` | `()` | `Duration` | Call once a frame: the time since the previous call |
| `delta` | `()` | `Duration` | The time between the last two ticks |
| `delta_seconds` | `()` | `float` | `delta()` in seconds, as a `float` |
| `frames` | `()` | `unsigned long int` | How many ticks so far |
| `fps` | `()` | `float` | Frames per second, smoothed over recent frames |
| `total` | `()` | `Duration` | The time since the clock started |
| `limit` | `(float: target_fps)` | `void` | Waits out the rest of the frame so the loop runs at no more than `target_fps` |

# units

`units` converts between units of measurement and keeps quantities with units attached, with the units checked while compiling. Meters can't be converted to seconds, and an energy can't be mixed up with a torque, even though both are newton meters. Composite units are made by multiplying and dividing units, so any unit can be built, even an unusual one. It's Fizmo's `fizmo::units`.

```walnut
import module.units
```

Everything is in the namespace `std::units`. Values are `float` unless you pick another number type; see [Number types](#number-types).

## A first example

```walnut
import module.units
import module.io

using namespace std::units;

function main() -> int {
    std::io::println(convert(10.0, distance::foot, distance::meter));
    std::io::println(convert(100.0, temperature::celsius, temperature::fahrenheit));

    const EnergyUnit: newton_meter = force::newton * distance::meter;
    std::io::println(convert(1.0, energy::kilowatt_hour, newton_meter));

    EnergyQuantity: work = quantity(10.0, force::newton) * quantity(2.0, distance::meter);
    std::io::println(work.value_in(energy::calorie));
    return 0;
} end function main
```

This prints `3.048`, `212`, `3600000` and `4.77691793254991879239514665138053`.

## Units

A unit is a `Unit<L, M, T, I, K, N, J, A, Kind>`. The eight numbers are the powers of length, mass, time, electric current, temperature, amount of substance, luminous intensity and angle, so a newton is `Unit<1, 1, -2, 0, 0, 0, 0, 0, kind::force>`. The kind says what the unit measures (see [Kinds](#kinds)). Named types such as `LengthUnit`, `ForceUnit` and `EnergyUnit` are easier to write.

| Written | Gives |
|---|---|
| `a * b`, `a / b` | A composite unit, such as `distance::meter / time::second`. Its kind is `kind::generic` |
| `2.0 * u`, `u * 2.0`, `u / 2.0` | The same kind of unit, scaled |
| `1.0 / u` | A unit with the opposite powers, such as hertz from seconds |
| `u.pow<2>()` | A power of a unit. `distance::meter.pow<2>()` is an area and `pow<3>()` a volume; other powers are `kind::generic` |
| `prefixed(0.001, u)` | A scaled unit, the same as `0.001 * u` |
| `u.as_generic()` | The unit with its kind dropped |
| `kind_cast<kind::energy>(u)` | The unit as a different kind with the same dimension, when you mean it |
| `Unit::dimension_text()` | The dimension in SI symbols, such as `m^2·kg·s^-2` for `EnergyUnit` |
| `u.scale`, `u.offset` | The unit in SI base units: a value `x` in `u` is `x * scale + offset` |
| `value_cast<long float>(u)` | The unit holding another number type (see [Number types](#number-types)) |

A new unit can be built and given a name in one line. Made-up units work the same way:

```walnut
const VelocityUnit: furlongs_per_fortnight = distance::furlong / time::fortnight;
const Unit<0, 3, -1, 0, 0, 0, 0, 1>: odd = mass::kilogram.pow<3>() * angle::degree / time::hour;
```

## Converting

| Function | Does |
|---|---|
| `convert(value, from, to)` | Converts a value between two units. The units must have the same dimension and compatible kinds, or the program doesn't compile |
| `to_base(value, unit)`, `from_base(value, unit)` | Converts to and from SI base units |
| `scale_ratio(from, to)` | How many `to` make one `from` |
| `same_dimension(a, b)`, `same_kind(a, b)` | Whether two units could be converted |

The results are rounded to 33 significant digits, so that conversions such as 100 °C to °F come out as `212` instead of showing the last bits of float rounding. With other number types they're rounded the same way, to two digits fewer than the type holds (see [Number types](#number-types)).

## Number types

Units and quantities work with any number type: `short float`, `float`, `long float`, `double` and the wider floats, the hardware types such as `std::hardware_double`, and integers. The number type is the last template argument, after the kind, and it is `float` when it's left out, so `LengthUnit`, `EnergyQuantity` and the rest are the `float` ones.

```walnut
import module.units
import module.io

using namespace std::units;

function main() -> int {
    auto: precise = quantity(static_cast<long float>(1) / static_cast<long float>(3), distance::kilometer);
    std::io::println(precise.value_in(distance::meter));

    const KindUnit<kind::length, std::hardware_double>: km = value_cast<std::hardware_double>(distance::kilometer);
    KindQuantity<kind::length, std::hardware_double>: fast = quantity(static_cast<std::hardware_double>(1.5), km);

    const KindUnit<kind::length, long float>: exact_mile{1609.344l, 0.0l};
    std::io::println(convert(static_cast<long float>(1), exact_mile, value_cast<long float>(distance::meter)));
    return 0;
} end function main
```

| Written | Gives |
|---|---|
| `Unit<L, M, T, I, K, N, J, A, Kind, V>`, `KindUnit<Kind, V>`, `KindQuantity<Kind, V>`, `QuantityOf<SomeUnit, V>` | A unit or quantity that holds `V` |
| `quantity(value, u)` | A quantity holding the value's type, so a `long float` value gives a `long float` quantity. An integer value takes the unit's type instead |
| `convert(value, from, to)`, `to_base`, `from_base` | Work in the value's type, the same way |
| `value_cast<V>(u)`, `value_cast<V>(q)` | The unit or quantity holding `V` instead |
| `u.value_type`, `q.value_type` | The number type it holds |
| `2 * u`, `u / 3`, `q * 0.5` | Any number can scale a unit or quantity, whatever type it holds |

Two units or quantities have to hold the same type to be multiplied, divided, added or compared; `value_cast` one of them first. `convert` and `value_in` don't mind, because they work in the value's type.

The named units such as `distance::mile` are `float` units, with about 34 significant digits. A value of a wider type converted with them is as exact as its type wherever the unit's numbers are whole (meters, kilometers, hours), and is rounded to the unit's precision otherwise, so `convert(1, distance::mile, distance::meter)` in `long float` gives `1609.344` and not `1609.34399999999999999999999999999998517...`. To go past a `float` unit's precision, make the unit in the wider type with a literal of that type, as `exact_mile` is above.

## While compiling

Units, quantities and conversions all work while compiling, so they can be `constexpr`, checked with `static_assert`, and used for array sizes and template arguments. The value worked out while compiling is the same one the program would get.

```walnut
import module.units
import module.io

using namespace std::units;

constexpr EnergyUnit: newton_meter = force::newton * distance::meter;
constexpr float: foot = convert(1.0, distance::foot, distance::meter);
constexpr VelocityQuantity: speed = quantity(72.0, velocity::kilometers_per_hour);
constexpr LengthQuantity: trip = speed * quantity(30.0, time::minute);

static_assert(foot > 0.3047 && foot < 0.3049, "a foot in meters");
static_assert(trip.value_in(distance::kilometer) == 36.0, "72 km/h for half an hour");

function main() -> int {
    array[static_cast<int>(trip.value_in(distance::kilometer))] float: marks;
    std::io::println(countof(marks), " ", trip.value_in(distance::mile));
    return 0;
} end function main
```

This prints `36 22.3693629205440229062276306370795`.

## Quantities

A `Quantity` is a value with a unit, stored in SI base units. `quantity(value, unit)` makes one, and `q.value_in(unit)` (or `value_in(q, unit)`) reads it in any compatible unit. Each named unit type has a matching quantity type: `LengthQuantity`, `EnergyQuantity`, `TorqueQuantity` and so on, and `QuantityOf<SomeUnit>` names the quantity type for any unit.

| Written | Gives |
|---|---|
| `a + b`, `a - b` | The sum or difference. The quantities must have the same dimension and compatible kinds |
| `a * b`, `a / b` | A quantity of the composite dimension, with `kind::generic` |
| `q * 2.0`, `2.0 * q`, `q / 2.0` | A scaled quantity of the same kind |
| `1.0 / q`, `reciprocal(q)` | A quantity with the opposite powers |
| `==`, `!=`, `<`, `>`, `<=`, `>=` | Comparisons between compatible quantities |
| `q.base` | The value in SI base units |
| `q.to_string()` | The base value and its dimension, such as `20 m^2·kg·s^-2` |
| `q.as_generic()`, `kind_cast<kind::torque>(q)` | The same as for units |

```walnut
import module.units
import module.io

using namespace std::units;

function main() -> int {
    VelocityQuantity: speed = quantity(72.0, velocity::kilometers_per_hour);
    TimeQuantity: trip = quantity(30.0, time::minute);
    LengthQuantity: gone = speed * trip;
    std::io::println(gone.value_in(distance::mile), " ", (speed * 2.0).value_in(velocity::meters_per_second));
    return 0;
} end function main
```

This prints `22.3693629205440229062276306370795 40`.

## Kinds

Some quantities share a dimension but are different things. Energy and torque are both newton meters; hertz and becquerels are both 1/s; grays and sieverts are both J/kg. Every named unit has a kind, a struct in `std::units::kind`, and units or quantities of two different kinds can't be converted, added or compared, even with the same dimension. Each of these is a compile error:

```walnut
const EnergyUnit: e = torque::newton_meter;
float: x = convert(1.0, radiation::becquerel, frequency::hertz);
auto: y = quantity(1.0, energy::joule) + quantity(1.0, torque::newton_meter);
```

The rules are:
- **Composite units have no particular kind.** `force::newton * distance::meter` is `kind::generic`, which can be stored as any kind with the same dimension. That is how both `EnergyUnit` and `TorqueUnit` can be made from newtons and meters.
- **A named kind never turns into a different one.** Torque can't become energy, and the other way round, except through `kind_cast`.
- **A sub-kind mixes with its parent.** Impulse is a sub-kind of momentum, so newton seconds and kilogram meters per second can be added and converted.
- **Generic mixes with everything.** Converting between `energy::joule` and `force::newton * distance::meter` works.

The kinds are `dimensionless`, `length`, `mass`, `time`, `current`, `temperature`, `temperature_interval`, `temperature_point`, `amount`, `luminous`, `angle`, `frequency`, `activity`, `velocity`, `acceleration`, `angular_velocity`, `area`, `volume`, `density_2d`, `density_3d`, `momentum`, `impulse`, `force`, `energy`, `torque`, `power`, `pressure`, `absorbed_dose`, `equivalent_dose`, `charge`, `voltage`, `resistance`, `conductance`, `capacitance`, `inductance`, `magnetic_flux`, `mass_flow_rate`, `volume_flow_rate`, `area_flow_rate`, `molar_flow_rate`, `molarity_volume`, `molarity_mass`, `specific_area` and `specific_volume`, plus `generic`. Each has a unit type and a quantity type named after it: `kind::mass_flow_rate` has `MassFlowRateUnit` and `MassFlowRateQuantity`.

**Your own kinds.** A kind is a struct. `kind_of<Self, L, M, T, I, K, N, J, A>` gives it a dimension, `kind_like<Self, Other>` copies another kind's dimension, and `subkind_of<Self, Parent>` makes a sub-kind. `KindUnit<K>` and `KindQuantity<K>` are its unit and quantity types:

```walnut
import module.units
import module.io

using namespace std::units;

struct spin_rate inherits kind_like<spin_rate, kind::angular_velocity> {
} end struct spin_rate

using SpinRateUnit = KindUnit<spin_rate>;

function main() -> int {
    const SpinRateUnit: rps = angle::revolution / time::second;
    std::io::println(convert(1.0, rps, angle::radian / time::second));
    return 0;
} end function main
```

This prints `6.28318530717958647692528676655901`. A `SpinRateUnit` can't be converted to or from units of `kind::angular_velocity`, but generic units such as `angle::radian / time::second` work with both.

## Temperatures

Celsius, Fahrenheit and the other scales with a zero point of their own are temperature points (`TemperaturePointUnit`). A point can be converted to another point scale or to kelvin, but multiplying or dividing one has no meaning, so `energy::joule / temperature::celsius` is a compile error that says to use an interval unit. The interval units (`kelvin_interval`, `celsius_interval`, `fahrenheit_interval`) measure differences and work in composites such as J/(kg·°C). Kelvin and Rankine start at absolute zero, so they work both ways.

Quantities follow the same rules: two points can't be added, the difference of two points is an interval, and a point plus an interval is a point.

```walnut
import module.units
import module.io

using namespace std::units;

function main() -> int {
    TemperaturePointQuantity: morning = quantity(20.0, temperature::celsius);
    TemperaturePointQuantity: noon = quantity(30.0, temperature::celsius);
    TemperatureIntervalQuantity: rise = noon - morning;
    TemperaturePointQuantity: later = noon + quantity(9.0, temperature::fahrenheit_interval);
    std::io::println(rise.value_in(temperature::fahrenheit_interval), " ", later.value_in(temperature::celsius));
    return 0;
} end function main
```

This prints `18 35`.

## The units

The units are in namespaces named after what they measure. Most metric units also come with every SI prefix from quecto to quetta (`distance::kilometer`, `time::millisecond`, `energy::megaelectronvolt`, `area::square_centimeter`, `volume::cubic_millimeter`).

| Namespace | Some of its units |
|---|---|
| `distance` | `meter`, `angstrom`, `micron`, `inch`, `foot`, `yard`, `mile`, `nautical_mile`, `furlong`, `fathom`, `au`, `light_year`, `parsec`, `point`, `pica`; `light_time(seconds)` makes a light-distance unit |
| `time` | `second`, `minute`, `hour`, `day`, `week`, `fortnight`, `year`, `century`, `millennium`, `planck_time` |
| `mass` | `gram`, `tonne`, `grain`, `ounce`, `pound`, `stone`, `ton_us`, `slug` |
| `angle` | `radian`, `degree`, `gradian`, `arcminute`, `arcsecond`, `turn`, `revolution` |
| `temperature` | `kelvin`, `celsius`, `fahrenheit`, `rankine`, `reaumur`, `romer`, `delisle`, `newton`, `kelvin_interval`, `celsius_interval`, `fahrenheit_interval` |
| `amount` | `mole` |
| `area` | `square_meter` and the other `square_` units, `acre`, `hectare` |
| `volume` | `cubic_meter` and the other `cubic_` units, `liter`, US and imperial gallons, quarts, pints, cups and spoons |
| `velocity` | `meters_per_second`, `kilometers_per_hour`, `miles_per_hour`, `feet_per_second`, `knot`, `light_speed` |
| `acceleration` | `meters_per_second_squared`, `feet_per_second_squared`, `gal`, `standard_gravity`; `g_force(n)` |
| `force` | `newton`, `dyne`, `gram_force`, `pound_force`, `poundal`, `sthene`, `ton_force` |
| `energy` | `joule`, `watt_hour`, `erg`, `calorie`, `food_calorie`, `btu`, `therm`, `electronvolt`, `foot_pound_force` |
| `power` | `watt`, `horsepower`, `metric_horsepower`, `electric_horsepower` |
| `torque` | `newton_meter`, `pound_foot`, `pound_inch` |
| `pressure` | `pascal_`, `bar`, `atmosphere`, `torr`, `mmHg`, `psi` |
| `frequency` | `hertz`, `rpm`, `bpm`; `period_second`, `period_minute`, `period_hour` and `period_day` take a period and give a frequency |
| `momentum`, `impulse` | `kilogram_meter_per_second`, `gram_centimeter_per_second`; `newton_second`, `pound_force_second` |
| `current`, `charge`, `voltage`, `resistance`, `capacitance` | `ampere`, `coulomb`, `ampere_hour`, `faraday`, `volt`, `ohm`, `farad`, and the CGS units |
| `radiation` | `gray`, `rad` (absorbed dose), `sievert`, `rem` (equivalent dose), `becquerel`, `curie`, `rutherford` (activity) |
| `density` | mass per area and mass per volume, such as `gram_per_cubic_centimeter`, `pound_per_cubic_foot` |
| `mass_flow`, `volume_flow`, `area_flow`, `molar_flow` | flow rates, such as `liter_per_minute`, `us_gallon_per_hour` |
| `concentration` | `molar` and other moles per volume or mass |
| `dosage` | volume and area per mass, such as `liter_per_kilogram` |

The values come from Fizmo, with 36 significant digits, and a program only includes the units it uses.

## Reference

Every public name in `units`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::units`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `operator*` | `(const Unit<L1, M1, T1, I1, K1, N1, J1, A1, Q1>&: a, const Unit<L2, M2, T2, I2, K2, N2, J2, A2, Q2>&: b)`<br>`(S: k, const Unit<L, M, T, I, K, N, J, A, Q, V>&: u)`<br>`(const Unit<L, M, T, I, K, N, J, A, Q, V>&: u, S: k)`<br>`(const Quantity<L1, M1, T1, I1, K1, N1, J1, A1, Q1>&: a, const Quantity<L2, M2, T2, I2, K2, N2, J2, A2, Q2>&: b)`<br>`(const Quantity<L, M, T, I, K, N, J, A, Q, V>&: a, S: k)`<br>`(S: k, const Quantity<L, M, T, I, K, N, J, A, Q, V>&: a)` | `Unit<L1 + L2, M1 + M2, T1 + T2, I1 + I2, K1 + K2, N1 + N2, J1 + J2, A1 + A2>`<br>`Unit<L, M, T, I, K, N, J, A, Q>`<br>`Quantity<L1 + L2, M1 + M2, T1 + T2, I1 + I2, K1 + K2, N1 + N2, J1 + J2, A1 + A2>`<br>`Quantity<L, M, T, I, K, N, J, A, Q>` | A number times a unit or quantity, or two units or quantities multiplied, giving a composite of `kind::generic` |
| `operator/` | `(const Unit<L1, M1, T1, I1, K1, N1, J1, A1, Q1>&: a, const Unit<L2, M2, T2, I2, K2, N2, J2, A2, Q2>&: b)`<br>`(const Unit<L, M, T, I, K, N, J, A, Q, V>&: u, S: k)`<br>`(S: k, const Unit<L, M, T, I, K, N, J, A, Q, V>&: u)`<br>`(const Quantity<L1, M1, T1, I1, K1, N1, J1, A1, Q1>&: a, const Quantity<L2, M2, T2, I2, K2, N2, J2, A2, Q2>&: b)`<br>`(const Quantity<L, M, T, I, K, N, J, A, Q, V>&: a, S: k)`<br>`(S: k, const Quantity<L, M, T, I, K, N, J, A, Q, V>&: a)` | `Unit<L1 - L2, M1 - M2, T1 - T2, I1 - I2, K1 - K2, N1 - N2, J1 - J2, A1 - A2>`<br>`Unit<L, M, T, I, K, N, J, A, Q>`<br>`Unit<0 - L, 0 - M, 0 - T, 0 - I, 0 - K, 0 - N, 0 - J, 0 - A>`<br>`Quantity<L1 - L2, M1 - M2, T1 - T2, I1 - I2, K1 - K2, N1 - N2, J1 - J2, A1 - A2>`<br>`Quantity<L, M, T, I, K, N, J, A, Q>`<br>`Quantity<0 - L, 0 - M, 0 - T, 0 - I, 0 - K, 0 - N, 0 - J, 0 - A>` | A unit or quantity divided by a number, or one divided by another, giving a composite |
| `prefixed<L, M, T, I, K, N, J, A, Q, V, S>` | `(S: factor, const Unit<L, M, T, I, K, N, J, A, Q, V>&: base)` | `Unit<L, M, T, I, K, N, J, A, Q, V>` | A scaled unit, the same as `factor * base` |
| `kind_cast<Q2, L, M, T, I, K, N, J, A, Q>` | `(const Unit<L, M, T, I, K, N, J, A, Q>&: u)`<br>`(const ReciprocalUnit<L, M, T, I, K, N, J, A, Q>&: u)`<br>`(const Quantity<L, M, T, I, K, N, J, A, Q>&: q)` | `Unit<L, M, T, I, K, N, J, A, Q2>`<br>`ReciprocalUnit<L, M, T, I, K, N, J, A, Q2>`<br>`Quantity<L, M, T, I, K, N, J, A, Q2>` | A unit or quantity as another kind with the same dimension |
| `Dimensioned<U>` (concept) | | `bool` | True for units and quantities |
| `UnitLike<U>` (concept) | | `bool` | True for unit types |
| `same_dimension<A, B>` | `(const A&: a, const B&: b)` | `bool` | Whether two units have the same dimension |
| `same_kind<A, B>` | `(const A&: a, const B&: b)` | `bool` | Whether two units could be converted |
| `convert<X, A, B>` | `(X: value, const A&: source, const B&: target)` | `X`, or the units' type for an integer `X` | Converts a value between two units of the same dimension and compatible kinds; anything else doesn't compile |
| `to_base<X, U>` | `(X: value, const U&: source)` | `X`, or the unit's type for an integer `X` | A value in `unit` converted to SI base units |
| `from_base<X, U>` | `(X: base, const U&: target)` | `X`, or the unit's type for an integer `X` | A value in SI base units converted to `unit` |
| `scale_ratio<A, B>` | `(const A&: source, const B&: target)` | the units' common type | How many `to` make one `from` |
| `quantity<X, U>` | `(X: value, const U&: u)` | `QuantityOf<U, X>` (the unit's type for an integer `X`) | A quantity of `value` in `u`, kept in SI base units |
| `value_in<L, M, T, I, K, N, J, A, Q, V, U>` | `(const Quantity<L, M, T, I, K, N, J, A, Q, V>&: q, const U&: u)` | `V` | A quantity's value in a compatible unit |
| `value_cast<W>` | `(const Unit<L, M, T, I, K, N, J, A, Q, V>&: u)`<br>`(const ReciprocalUnit<L, M, T, I, K, N, J, A, Q, V>&: u)`<br>`(const Quantity<L, M, T, I, K, N, J, A, Q, V>&: q)` | the same with `W` | The unit or quantity holding another number type |
| `operator+` | `(const Quantity<L, M, T, I, K, N, J, A, Q1>&: a, const Quantity<L, M, T, I, K, N, J, A, Q2>&: b)` | `Quantity<L, M, T, I, K, N, J, A, detail::or_generic<detail::add_kind<Q1, Q2>>>` | The sum of two quantities of the same dimension and compatible kinds |
| `operator-` | `(const Quantity<L, M, T, I, K, N, J, A, Q1>&: a, const Quantity<L, M, T, I, K, N, J, A, Q2>&: b)`<br>`(const Quantity<L, M, T, I, K, N, J, A, Q>&: a)` | `Quantity<L, M, T, I, K, N, J, A, detail::or_generic<detail::sub_kind<Q1, Q2>>>`<br>`Quantity<L, M, T, I, K, N, J, A, Q>` | The difference of two quantities; two temperature points give an interval |
| `reciprocal<L, M, T, I, K, N, J, A, Q>` | `(const Quantity<L, M, T, I, K, N, J, A, Q>&: a)` | `Quantity<0 - L, 0 - M, 0 - T, 0 - I, 0 - K, 0 - N, 0 - J, 0 - A>` | A unit or quantity with the opposite powers |
| `operator==` | `(const Quantity<L, M, T, I, K, N, J, A, Q1>&: a, const Quantity<L, M, T, I, K, N, J, A, Q2>&: b)` | `bool` | True when the two are equal |
| `operator<` | `(const Quantity<L, M, T, I, K, N, J, A, Q1>&: a, const Quantity<L, M, T, I, K, N, J, A, Q2>&: b)` | `bool` | True when this one comes before the other |
| `KindUnit<Q, V = float>` (type) | | `detail::unit_from<Q::dims, Q, V>::type` | The unit type for a kind |
| `KindReciprocalUnit<Q, V = float>` (type) | | `detail::reciprocal_from<Q::dims, Q, V>::type` | The reciprocal unit type for a kind |
| `KindQuantity<Q, V = float>` (type) | | `detail::quantity_from<Q::dims, Q, V>::type` | The quantity type for a kind |
| `QuantityOf<U, V = U::value_type>` (type) | | `detail::quantity_from<U::dims, U::kind_type, V>::type` | The quantity type for a unit type |
| `DimensionlessUnit` (type) | | `KindUnit<kind::dimensionless>` | A unit of no dimension |
| `LengthUnit` (type) | | `KindUnit<kind::length>` | A unit of length |
| `MassUnit` (type) | | `KindUnit<kind::mass>` | A unit of mass |
| `TimeUnit` (type) | | `KindUnit<kind::time>` | A unit of time |
| `CurrentUnit` (type) | | `KindUnit<kind::current>` | A unit of current |
| `TemperatureUnit` (type) | | `KindUnit<kind::temperature>` | A unit of temperature |
| `TemperatureIntervalUnit` (type) | | `KindUnit<kind::temperature_interval>` | A unit of temperature interval |
| `TemperaturePointUnit` (type) | | `KindUnit<kind::temperature_point>` | A unit of temperature point |
| `AmountUnit` (type) | | `KindUnit<kind::amount>` | A unit of amount |
| `LuminousUnit` (type) | | `KindUnit<kind::luminous>` | A unit of luminous |
| `AngleUnit` (type) | | `KindUnit<kind::angle>` | A unit of angle |
| `FrequencyUnit` (type) | | `KindUnit<kind::frequency>` | A unit of frequency |
| `ActivityUnit` (type) | | `KindUnit<kind::activity>` | A unit of activity |
| `VelocityUnit` (type) | | `KindUnit<kind::velocity>` | A unit of velocity |
| `AccelerationUnit` (type) | | `KindUnit<kind::acceleration>` | A unit of acceleration |
| `AngularVelocityUnit` (type) | | `KindUnit<kind::angular_velocity>` | A unit of angular velocity |
| `AreaUnit` (type) | | `KindUnit<kind::area>` | A unit of area |
| `VolumeUnit` (type) | | `KindUnit<kind::volume>` | A unit of volume |
| `Density2DUnit` (type) | | `KindUnit<kind::density_2d>` | A unit of density2D |
| `Density3DUnit` (type) | | `KindUnit<kind::density_3d>` | A unit of density3D |
| `MomentumUnit` (type) | | `KindUnit<kind::momentum>` | A unit of momentum |
| `ImpulseUnit` (type) | | `KindUnit<kind::impulse>` | A unit of impulse |
| `ForceUnit` (type) | | `KindUnit<kind::force>` | A unit of force |
| `EnergyUnit` (type) | | `KindUnit<kind::energy>` | A unit of energy |
| `TorqueUnit` (type) | | `KindUnit<kind::torque>` | A unit of torque |
| `PowerUnit` (type) | | `KindUnit<kind::power>` | A unit of power |
| `PressureUnit` (type) | | `KindUnit<kind::pressure>` | A unit of pressure |
| `AbsorbedDoseUnit` (type) | | `KindUnit<kind::absorbed_dose>` | A unit of absorbed dose |
| `EquivalentDoseUnit` (type) | | `KindUnit<kind::equivalent_dose>` | A unit of equivalent dose |
| `ChargeUnit` (type) | | `KindUnit<kind::charge>` | A unit of charge |
| `VoltageUnit` (type) | | `KindUnit<kind::voltage>` | A unit of voltage |
| `ResistanceUnit` (type) | | `KindUnit<kind::resistance>` | A unit of resistance |
| `ConductanceUnit` (type) | | `KindUnit<kind::conductance>` | A unit of conductance |
| `CapacitanceUnit` (type) | | `KindUnit<kind::capacitance>` | A unit of capacitance |
| `InductanceUnit` (type) | | `KindUnit<kind::inductance>` | A unit of inductance |
| `MagneticFluxUnit` (type) | | `KindUnit<kind::magnetic_flux>` | A unit of magnetic flux |
| `MassFlowRateUnit` (type) | | `KindUnit<kind::mass_flow_rate>` | A unit of mass flow rate |
| `VolumeFlowRateUnit` (type) | | `KindUnit<kind::volume_flow_rate>` | A unit of volume flow rate |
| `AreaFlowRateUnit` (type) | | `KindUnit<kind::area_flow_rate>` | A unit of area flow rate |
| `MolarFlowRateUnit` (type) | | `KindUnit<kind::molar_flow_rate>` | A unit of molar flow rate |
| `MolarityVolumeUnit` (type) | | `KindUnit<kind::molarity_volume>` | A unit of molarity volume |
| `MolarityMassUnit` (type) | | `KindUnit<kind::molarity_mass>` | A unit of molarity mass |
| `SpecificAreaUnit` (type) | | `KindUnit<kind::specific_area>` | A unit of specific area |
| `SpecificVolumeUnit` (type) | | `KindUnit<kind::specific_volume>` | A unit of specific volume |
| `DimensionlessQuantity` (type) | | `KindQuantity<kind::dimensionless>` | A quantity of no dimension |
| `LengthQuantity` (type) | | `KindQuantity<kind::length>` | A quantity of length |
| `MassQuantity` (type) | | `KindQuantity<kind::mass>` | A quantity of mass |
| `TimeQuantity` (type) | | `KindQuantity<kind::time>` | A quantity of time |
| `CurrentQuantity` (type) | | `KindQuantity<kind::current>` | A quantity of current |
| `TemperatureQuantity` (type) | | `KindQuantity<kind::temperature>` | A quantity of temperature |
| `TemperatureIntervalQuantity` (type) | | `KindQuantity<kind::temperature_interval>` | A quantity of temperature interval |
| `TemperaturePointQuantity` (type) | | `KindQuantity<kind::temperature_point>` | A quantity of temperature point |
| `AmountQuantity` (type) | | `KindQuantity<kind::amount>` | A quantity of amount |
| `LuminousQuantity` (type) | | `KindQuantity<kind::luminous>` | A quantity of luminous |
| `AngleQuantity` (type) | | `KindQuantity<kind::angle>` | A quantity of angle |
| `FrequencyQuantity` (type) | | `KindQuantity<kind::frequency>` | A quantity of frequency |
| `ActivityQuantity` (type) | | `KindQuantity<kind::activity>` | A quantity of activity |
| `VelocityQuantity` (type) | | `KindQuantity<kind::velocity>` | A quantity of velocity |
| `AccelerationQuantity` (type) | | `KindQuantity<kind::acceleration>` | A quantity of acceleration |
| `AngularVelocityQuantity` (type) | | `KindQuantity<kind::angular_velocity>` | A quantity of angular velocity |
| `AreaQuantity` (type) | | `KindQuantity<kind::area>` | A quantity of area |
| `VolumeQuantity` (type) | | `KindQuantity<kind::volume>` | A quantity of volume |
| `Density2DQuantity` (type) | | `KindQuantity<kind::density_2d>` | A quantity of density2D |
| `Density3DQuantity` (type) | | `KindQuantity<kind::density_3d>` | A quantity of density3D |
| `MomentumQuantity` (type) | | `KindQuantity<kind::momentum>` | A quantity of momentum |
| `ImpulseQuantity` (type) | | `KindQuantity<kind::impulse>` | A quantity of impulse |
| `ForceQuantity` (type) | | `KindQuantity<kind::force>` | A quantity of force |
| `EnergyQuantity` (type) | | `KindQuantity<kind::energy>` | A quantity of energy |
| `TorqueQuantity` (type) | | `KindQuantity<kind::torque>` | A quantity of torque |
| `PowerQuantity` (type) | | `KindQuantity<kind::power>` | A quantity of power |
| `PressureQuantity` (type) | | `KindQuantity<kind::pressure>` | A quantity of pressure |
| `AbsorbedDoseQuantity` (type) | | `KindQuantity<kind::absorbed_dose>` | A quantity of absorbed dose |
| `EquivalentDoseQuantity` (type) | | `KindQuantity<kind::equivalent_dose>` | A quantity of equivalent dose |
| `ChargeQuantity` (type) | | `KindQuantity<kind::charge>` | A quantity of charge |
| `VoltageQuantity` (type) | | `KindQuantity<kind::voltage>` | A quantity of voltage |
| `ResistanceQuantity` (type) | | `KindQuantity<kind::resistance>` | A quantity of resistance |
| `ConductanceQuantity` (type) | | `KindQuantity<kind::conductance>` | A quantity of conductance |
| `CapacitanceQuantity` (type) | | `KindQuantity<kind::capacitance>` | A quantity of capacitance |
| `InductanceQuantity` (type) | | `KindQuantity<kind::inductance>` | A quantity of inductance |
| `MagneticFluxQuantity` (type) | | `KindQuantity<kind::magnetic_flux>` | A quantity of magnetic flux |
| `MassFlowRateQuantity` (type) | | `KindQuantity<kind::mass_flow_rate>` | A quantity of mass flow rate |
| `VolumeFlowRateQuantity` (type) | | `KindQuantity<kind::volume_flow_rate>` | A quantity of volume flow rate |
| `AreaFlowRateQuantity` (type) | | `KindQuantity<kind::area_flow_rate>` | A quantity of area flow rate |
| `MolarFlowRateQuantity` (type) | | `KindQuantity<kind::molar_flow_rate>` | A quantity of molar flow rate |
| `MolarityVolumeQuantity` (type) | | `KindQuantity<kind::molarity_volume>` | A quantity of molarity volume |
| `MolarityMassQuantity` (type) | | `KindQuantity<kind::molarity_mass>` | A quantity of molarity mass |
| `SpecificAreaQuantity` (type) | | `KindQuantity<kind::specific_area>` | A quantity of specific area |
| `SpecificVolumeQuantity` (type) | | `KindQuantity<kind::specific_volume>` | A quantity of specific volume |

### `std::units::Dims<L, M, T, I, K, N, J, A>` (struct)

The eight powers of length, mass, time, current, temperature, amount, luminous intensity and angle.

### `std::units::kind`: 46 types with the same members

The kinds of quantity. Two different named kinds can't be converted into each other, except through `kind_cast`.

| Type | Made with | What it is |
|---|---|---|
| `generic` |  | Quantities of generic |
| `none` |  | Quantities of none |
| `dimensionless` |  | Quantities of dimensionless |
| `length` |  | Quantities of length |
| `mass` |  | Quantities of mass |
| `time` |  | Quantities of time |
| `current` |  | Quantities of current |
| `temperature` |  | Quantities of temperature |
| `temperature_interval` |  | Quantities of temperature interval |
| `temperature_point` |  | Quantities of temperature point |
| `amount` |  | Quantities of amount |
| `luminous` |  | Quantities of luminous |
| `angle` |  | Quantities of angle |
| `frequency` |  | Quantities of frequency |
| `activity` |  | Quantities of activity |
| `velocity` |  | Quantities of velocity |
| `acceleration` |  | Quantities of acceleration |
| `angular_velocity` |  | Quantities of angular velocity |
| `area` |  | Quantities of area |
| `volume` |  | Quantities of volume |
| `density_2d` |  | Quantities of mass per area |
| `density_3d` |  | Quantities of mass per volume |
| `momentum` |  | Quantities of momentum |
| `impulse` |  | Quantities of impulse |
| `force` |  | Quantities of force |
| `energy` |  | Quantities of energy |
| `torque` |  | Quantities of torque |
| `power` |  | Quantities of power |
| `pressure` |  | Quantities of pressure |
| `absorbed_dose` |  | Quantities of absorbed dose |
| `equivalent_dose` |  | Quantities of equivalent dose |
| `charge` |  | Quantities of charge |
| `voltage` |  | Quantities of voltage |
| `resistance` |  | Quantities of resistance |
| `conductance` |  | Quantities of conductance |
| `capacitance` |  | Quantities of capacitance |
| `inductance` |  | Quantities of inductance |
| `magnetic_flux` |  | Quantities of magnetic flux |
| `mass_flow_rate` |  | Quantities of mass flow rate |
| `volume_flow_rate` |  | Quantities of volume flow rate |
| `area_flow_rate` |  | Quantities of area flow rate |
| `molar_flow_rate` |  | Quantities of molar flow rate |
| `molarity_volume` |  | Quantities of molarity volume |
| `molarity_mass` |  | Quantities of molarity mass |
| `specific_area` |  | Quantities of specific area |
| `specific_volume` |  | Quantities of specific volume |

Each of them has:

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `is_generic` (field) | | `static constexpr bool` | Whether it's the generic kind, which mixes with everything |
| `is_affine` (field) | | `static constexpr bool` | Whether values have their own zero point, as temperature points do |
| `dims` (type) | | `Dims<0, 0, 0, 0, 0, 0, 0, 0>` | Its dimension |
| `parent` (type) | | `generic` | The kind it's a sub-kind of, or itself |
| `interval` (type) | | `generic` | The kind of the difference between two of these |

### `std::units::Unit<L, M, T, I, K, N, J, A, Q, V>` (struct)

A unit: a scale and offset to SI base units, with its dimension and kind checked while compiling.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `kind_type` (type) | | `Q` | The unit's kind |
| `value_type` (type) | | `V` | The number type it holds (`float` unless given) |
| `dims` (type) | | `Dims<L, M, T, I, K, N, J, A>` | The unit's dimension |
| `scale` (field) | | `V` | How many SI base units one of these is |
| `offset` (field) | | `V` | The zero-point offset, for temperature points |
| `to_base` | `(V: x)` | `V` | A value in this unit in SI base units |
| `from_base` | `(V: b)` | `V` | A value in SI base units in this unit |
| `has_offset` | `()` | `bool` | Whether it has a zero-point offset |
| `as_generic` | `()` | `Unit<L, M, T, I, K, N, J, A>` | The unit with its kind dropped |
| `pow<P>` | `()` | `Unit<L * P, M * P, T * P, I * P, K * P, N * P, J * P, A * P, detail::pow_kind<Q, P>>` | The unit to a power; 2 of a length is an area |
| `dimension_text` (static) | `()` | `string` | The dimension in SI symbols, such as `m^2·kg·s^-2` |
| `operator Unit<L, M, T, I, K, N, J, A, Q2>` | `()` | `Unit<L, M, T, I, K, N, J, A, Q2>` | Converts a generic unit to a named kind of the same dimension |

### `std::units::ReciprocalUnit<L, M, T, I, K, N, J, A, Q, V>` (struct)

A unit with the opposite powers of another, such as hertz from seconds.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `kind_type` (type) | | `Q` | The unit's kind |
| `value_type` (type) | | `V` | The number type it holds (`float` unless given) |
| `dims` (type) | | `Dims<L, M, T, I, K, N, J, A>` | The unit's dimension |
| `scale` (field) | | `V` | How many SI base units one of these is |
| `to_base` | `(V: x)` | `V` | A value in this unit in SI base units |
| `from_base` | `(V: b)` | `V` | A value in SI base units in this unit |
| `has_offset` | `()` | `bool` | Always false |
| `dimension_text` (static) | `()` | `string` | The dimension in SI symbols |
| `operator ReciprocalUnit<L, M, T, I, K, N, J, A, Q2>` | `()` | `ReciprocalUnit<L, M, T, I, K, N, J, A, Q2>` | Converts a generic reciprocal unit to a named kind |

### `std::units::Quantity<L, M, T, I, K, N, J, A, Q, V>` (struct)

A value with a unit, stored in SI base units.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `kind_type` (type) | | `Q` | The quantity's kind |
| `value_type` (type) | | `V` | The number type it holds (`float` unless given) |
| `dims` (type) | | `Dims<L, M, T, I, K, N, J, A>` | Its dimension |
| `base` (field) | | `V` | The value in SI base units |
| `value_in<U>` | `(const U&: u)` | `V` | The value in a compatible unit |
| `as_generic` | `()` | `Quantity<L, M, T, I, K, N, J, A>` | The quantity with its kind dropped |
| `dimension_text` (static) | `()` | `string` | The dimension in SI symbols |
| `to_string` | `()` | `string` | The base value and its dimension, such as `20 m^2·kg·s^-2` |
| `operator Quantity<L, M, T, I, K, N, J, A, Q2>` | `()` | `Quantity<L, M, T, I, K, N, J, A, Q2>` | Converts a generic quantity to a named kind of the same dimension |

### `std::units::kind_of<Self, L_, M_, T_, I_, K_, N_, J_, A_>` (struct)

A base for your own kind with a given dimension.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `is_generic` (field) | | `static constexpr bool` | Whether it's the generic kind, which mixes with everything |
| `is_affine` (field) | | `static constexpr bool` | Whether values have their own zero point, as temperature points do |
| `dims` (type) | | `Dims<L_, M_, T_, I_, K_, N_, J_, A_>` | Its dimension |
| `parent` (type) | | `Self` | The kind it's a sub-kind of, or itself |
| `interval` (type) | | `Self` | The kind of the difference between two of these |

### `std::units::kind_like<Self, Like>` (struct)

A base for your own kind with another kind's dimension.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `is_generic` (field) | | `static constexpr bool` | Whether it's the generic kind, which mixes with everything |
| `is_affine` (field) | | `static constexpr bool` | Whether values have their own zero point, as temperature points do |
| `dims` (type) | | `Like::dims` | Its dimension |
| `parent` (type) | | `Self` | The kind it's a sub-kind of, or itself |
| `interval` (type) | | `Self` | The kind of the difference between two of these |

### `std::units::subkind_of<Self, Parent>` (struct)

A base for your own kind that mixes with a parent kind.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `is_generic` (field) | | `static constexpr bool` | Whether it's the generic kind, which mixes with everything |
| `is_affine` (field) | | `static constexpr bool` | Whether values have their own zero point, as temperature points do |
| `dims` (type) | | `Parent::dims` | Its dimension |
| `parent` (type) | | `Parent` | The kind it's a sub-kind of, or itself |
| `interval` (type) | | `Self` | The kind of the difference between two of these |

### `std::units::distance`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `meter` (constant) | `{1.0, 0.0}` | `const LengthUnit` | Equal to 1 m |
| `quectometer` (constant) | `{1.0e-30, 0.0}` | `const LengthUnit` | Equal to 1e-30 m |
| `rontometer` (constant) | `{1.0e-27, 0.0}` | `const LengthUnit` | Equal to 1e-27 m |
| `yoctometer` (constant) | `{1.0e-24, 0.0}` | `const LengthUnit` | Equal to 1e-24 m |
| `zeptometer` (constant) | `{1.0e-21, 0.0}` | `const LengthUnit` | Equal to 1e-21 m |
| `attometer` (constant) | `{1.0e-18, 0.0}` | `const LengthUnit` | Equal to 1e-18 m |
| `femtometer` (constant) | `{1.0e-15, 0.0}` | `const LengthUnit` | Equal to 1e-15 m |
| `picometer` (constant) | `{1.0e-12, 0.0}` | `const LengthUnit` | Equal to 1e-12 m |
| `nanometer` (constant) | `{1.0e-9, 0.0}` | `const LengthUnit` | Equal to 1e-09 m |
| `micrometer` (constant) | `{0.000001, 0.0}` | `const LengthUnit` | Equal to 1e-06 m |
| `millimeter` (constant) | `{0.001, 0.0}` | `const LengthUnit` | Equal to 0.001 m |
| `centimeter` (constant) | `{0.01, 0.0}` | `const LengthUnit` | Equal to 0.01 m |
| `decimeter` (constant) | `{0.1, 0.0}` | `const LengthUnit` | Equal to 0.1 m |
| `decameter` (constant) | `{10.0, 0.0}` | `const LengthUnit` | Equal to 10 m |
| `hectometer` (constant) | `{100.0, 0.0}` | `const LengthUnit` | Equal to 100 m |
| `kilometer` (constant) | `{1000.0, 0.0}` | `const LengthUnit` | Equal to 1000 m |
| `megameter` (constant) | `{1000000.0, 0.0}` | `const LengthUnit` | Equal to 1000000 m |
| `gigameter` (constant) | `{1000000000.0, 0.0}` | `const LengthUnit` | Equal to 1000000000 m |
| `terameter` (constant) | `{1000000000000.0, 0.0}` | `const LengthUnit` | Equal to 1000000000000 m |
| `petameter` (constant) | `{1000000000000000.0, 0.0}` | `const LengthUnit` | Equal to 1e15 m |
| `exameter` (constant) | `{1.0e18, 0.0}` | `const LengthUnit` | Equal to 1e18 m |
| `zettameter` (constant) | `{1.0e21, 0.0}` | `const LengthUnit` | Equal to 1e21 m |
| `yottameter` (constant) | `{1.0e24, 0.0}` | `const LengthUnit` | Equal to 1e24 m |
| `ronnameter` (constant) | `{1.0e27, 0.0}` | `const LengthUnit` | Equal to 1e27 m |
| `quettameter` (constant) | `{1.0e30, 0.0}` | `const LengthUnit` | Equal to 1e30 m |
| `angstrom` (constant) | `{1.0e-10, 0.0}` | `const LengthUnit` | Equal to 1e-10 m |
| `micron` (constant) | `{0.000001, 0.0}` | `const LengthUnit` | Equal to 1e-06 m |
| `bohr` (constant) | `{5.29177210544e-11, 0.0}` | `const LengthUnit` | Equal to 5.291772105e-11 m |
| `planck` (constant) | `{1.616255e-35, 0.0}` | `const LengthUnit` | Equal to 1.616255e-35 m |
| `thou` (constant) | `{0.0000254, 0.0}` | `const LengthUnit` | Equal to 2.54e-05 m |
| `barleycorn` (constant) |  | `const LengthUnit` | Equal to 0.008466666667 m |
| `inch` (constant) | `{0.0254, 0.0}` | `const LengthUnit` | Equal to 0.0254 m |
| `hand` (constant) | `{0.1016, 0.0}` | `const LengthUnit` | Equal to 0.1016 m |
| `foot` (constant) | `{0.3048, 0.0}` | `const LengthUnit` | Equal to 0.3048 m |
| `yard` (constant) | `{0.9144, 0.0}` | `const LengthUnit` | Equal to 0.9144 m |
| `fathom` (constant) | `{1.8288, 0.0}` | `const LengthUnit` | Equal to 1.8288 m |
| `rod` (constant) | `{5.0292, 0.0}` | `const LengthUnit` | Equal to 5.0292 m |
| `chain` (constant) | `{20.1168, 0.0}` | `const LengthUnit` | Equal to 20.1168 m |
| `furlong` (constant) | `{201.168, 0.0}` | `const LengthUnit` | Equal to 201.168 m |
| `mile` (constant) | `{1609.344, 0.0}` | `const LengthUnit` | Equal to 1609.344 m |
| `league` (constant) | `{4828.032, 0.0}` | `const LengthUnit` | Equal to 4828.032 m |
| `link` (constant) | `{0.201168, 0.0}` | `const LengthUnit` | Equal to 0.201168 m |
| `ell` (constant) | `{1.143, 0.0}` | `const LengthUnit` | Equal to 1.143 m |
| `nautical_mile` (constant) | `{1852.0, 0.0}` | `const LengthUnit` | Equal to 1852 m |
| `international_cable` (constant) | `{185.2, 0.0}` | `const LengthUnit` | Equal to 185.2 m |
| `us_cable` (constant) | `{219.456, 0.0}` | `const LengthUnit` | Equal to 219.456 m |
| `shackle` (constant) | `{27.432, 0.0}` | `const LengthUnit` | Equal to 27.432 m |
| `point` (constant) |  | `const LengthUnit` | Equal to 0.0003527777778 m |
| `pica` (constant) |  | `const LengthUnit` | Equal to 0.004233333333 m |
| `ligne` (constant) | `{0.002256, 0.0}` | `const LengthUnit` | Equal to 0.002256 m |
| `smoot` (constant) | `{1.7018, 0.0}` | `const LengthUnit` | Equal to 1.7018 m |
| `au` (constant) | `{149597870700.0, 0.0}` | `const LengthUnit` | Equal to 149597870700 m |
| `light_second` (constant) | `{299792458.0, 0.0}` | `const LengthUnit` | Equal to 299792458 m |
| `light_minute` (constant) | `{17987547480.0, 0.0}` | `const LengthUnit` | Equal to 17987547480 m |
| `light_hour` (constant) | `{1079252848800.0, 0.0}` | `const LengthUnit` | Equal to 1079252848800 m |
| `light_day` (constant) | `{25902068371200.0, 0.0}` | `const LengthUnit` | Equal to 25902068371200 m |
| `light_week` (constant) | `{181314478598400.0, 0.0}` | `const LengthUnit` | Equal to 181314478598400 m |
| `light_year` (constant) | `{9460730472580800.0, 0.0}` | `const LengthUnit` | Equal to 9.460730473e15 m |
| `parsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e16 m |
| `quectoparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e-14 m |
| `rontoparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e-11 m |
| `yoctoparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e-08 m |
| `zeptoparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e-05 m |
| `attoparsec` (constant) |  | `const LengthUnit` | Equal to 0.03085677581 m |
| `femtoparsec` (constant) |  | `const LengthUnit` | Equal to 30.85677581 m |
| `picoparsec` (constant) |  | `const LengthUnit` | Equal to 30856.77581 m |
| `nanoparsec` (constant) |  | `const LengthUnit` | Equal to 30856775.81 m |
| `microparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e10 m |
| `milliparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e13 m |
| `centiparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e14 m |
| `deciparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e15 m |
| `decaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e17 m |
| `hectoparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e18 m |
| `kiloparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e19 m |
| `megaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e22 m |
| `gigaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e25 m |
| `teraparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e28 m |
| `petaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e31 m |
| `exaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e34 m |
| `zettaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e37 m |
| `yottaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e40 m |
| `ronnaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e43 m |
| `quettaparsec` (constant) |  | `const LengthUnit` | Equal to 3.085677581e46 m |
| `light_time` | `(float: seconds)` | `LengthUnit` | The distance light travels in a time unit, such as a light-year |

### `std::units::time`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `second` (constant) | `{1.0, 0.0}` | `const TimeUnit` | Equal to 1 s |
| `quectosecond` (constant) | `{1.0e-30, 0.0}` | `const TimeUnit` | Equal to 1e-30 s |
| `rontosecond` (constant) | `{1.0e-27, 0.0}` | `const TimeUnit` | Equal to 1e-27 s |
| `yoctosecond` (constant) | `{1.0e-24, 0.0}` | `const TimeUnit` | Equal to 1e-24 s |
| `zeptosecond` (constant) | `{1.0e-21, 0.0}` | `const TimeUnit` | Equal to 1e-21 s |
| `attosecond` (constant) | `{1.0e-18, 0.0}` | `const TimeUnit` | Equal to 1e-18 s |
| `femtosecond` (constant) | `{1.0e-15, 0.0}` | `const TimeUnit` | Equal to 1e-15 s |
| `picosecond` (constant) | `{1.0e-12, 0.0}` | `const TimeUnit` | Equal to 1e-12 s |
| `nanosecond` (constant) | `{1.0e-9, 0.0}` | `const TimeUnit` | Equal to 1e-09 s |
| `microsecond` (constant) | `{0.000001, 0.0}` | `const TimeUnit` | Equal to 1e-06 s |
| `millisecond` (constant) | `{0.001, 0.0}` | `const TimeUnit` | Equal to 0.001 s |
| `centisecond` (constant) | `{0.01, 0.0}` | `const TimeUnit` | Equal to 0.01 s |
| `decisecond` (constant) | `{0.1, 0.0}` | `const TimeUnit` | Equal to 0.1 s |
| `decasecond` (constant) | `{10.0, 0.0}` | `const TimeUnit` | Equal to 10 s |
| `hectosecond` (constant) | `{100.0, 0.0}` | `const TimeUnit` | Equal to 100 s |
| `kilosecond` (constant) | `{1000.0, 0.0}` | `const TimeUnit` | Equal to 1000 s |
| `megasecond` (constant) | `{1000000.0, 0.0}` | `const TimeUnit` | Equal to 1000000 s |
| `gigasecond` (constant) | `{1000000000.0, 0.0}` | `const TimeUnit` | Equal to 1000000000 s |
| `terasecond` (constant) | `{1000000000000.0, 0.0}` | `const TimeUnit` | Equal to 1000000000000 s |
| `petasecond` (constant) | `{1000000000000000.0, 0.0}` | `const TimeUnit` | Equal to 1e15 s |
| `exasecond` (constant) | `{1.0e18, 0.0}` | `const TimeUnit` | Equal to 1e18 s |
| `zettasecond` (constant) | `{1.0e21, 0.0}` | `const TimeUnit` | Equal to 1e21 s |
| `yottasecond` (constant) | `{1.0e24, 0.0}` | `const TimeUnit` | Equal to 1e24 s |
| `ronnasecond` (constant) | `{1.0e27, 0.0}` | `const TimeUnit` | Equal to 1e27 s |
| `quettasecond` (constant) | `{1.0e30, 0.0}` | `const TimeUnit` | Equal to 1e30 s |
| `minute` (constant) | `{60.0, 0.0}` | `const TimeUnit` | Equal to 60 s |
| `hour` (constant) | `{3600.0, 0.0}` | `const TimeUnit` | Equal to 3600 s |
| `day` (constant) | `{86400.0, 0.0}` | `const TimeUnit` | Equal to 86400 s |
| `week` (constant) | `{604800.0, 0.0}` | `const TimeUnit` | Equal to 604800 s |
| `fortnight` (constant) | `{1209600.0, 0.0}` | `const TimeUnit` | Equal to 1209600 s |
| `year` (constant) | `{31557600.0, 0.0}` | `const TimeUnit` | Equal to 31557600 s |
| `decade` (constant) | `{315576000.0, 0.0}` | `const TimeUnit` | Equal to 315576000 s |
| `century` (constant) | `{3155760000.0, 0.0}` | `const TimeUnit` | Equal to 3155760000 s |
| `millennium` (constant) | `{31557600000.0, 0.0}` | `const TimeUnit` | Equal to 31557600000 s |
| `planck_time` (constant) | `{5.391247e-44, 0.0}` | `const TimeUnit` | Equal to 5.391247e-44 s |

### `std::units::mass`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `gram` (constant) | `{0.001, 0.0}` | `const MassUnit` | Equal to 0.001 kg |
| `quectogram` (constant) | `{1.0e-33, 0.0}` | `const MassUnit` | Equal to 1e-33 kg |
| `rontogram` (constant) | `{1.0e-30, 0.0}` | `const MassUnit` | Equal to 1e-30 kg |
| `yoctogram` (constant) | `{1.0e-27, 0.0}` | `const MassUnit` | Equal to 1e-27 kg |
| `zeptogram` (constant) | `{1.0e-24, 0.0}` | `const MassUnit` | Equal to 1e-24 kg |
| `attogram` (constant) | `{1.0e-21, 0.0}` | `const MassUnit` | Equal to 1e-21 kg |
| `femtogram` (constant) | `{1.0e-18, 0.0}` | `const MassUnit` | Equal to 1e-18 kg |
| `picogram` (constant) | `{1.0e-15, 0.0}` | `const MassUnit` | Equal to 1e-15 kg |
| `nanogram` (constant) | `{1.0e-12, 0.0}` | `const MassUnit` | Equal to 1e-12 kg |
| `microgram` (constant) | `{1.0e-9, 0.0}` | `const MassUnit` | Equal to 1e-09 kg |
| `milligram` (constant) | `{0.000001, 0.0}` | `const MassUnit` | Equal to 1e-06 kg |
| `centigram` (constant) | `{0.00001, 0.0}` | `const MassUnit` | Equal to 1e-05 kg |
| `decigram` (constant) | `{0.0001, 0.0}` | `const MassUnit` | Equal to 0.0001 kg |
| `decagram` (constant) | `{0.01, 0.0}` | `const MassUnit` | Equal to 0.01 kg |
| `hectogram` (constant) | `{0.1, 0.0}` | `const MassUnit` | Equal to 0.1 kg |
| `kilogram` (constant) | `{1.0, 0.0}` | `const MassUnit` | Equal to 1 kg |
| `megagram` (constant) | `{1000.0, 0.0}` | `const MassUnit` | Equal to 1000 kg |
| `gigagram` (constant) | `{1000000.0, 0.0}` | `const MassUnit` | Equal to 1000000 kg |
| `teragram` (constant) | `{1000000000.0, 0.0}` | `const MassUnit` | Equal to 1000000000 kg |
| `petagram` (constant) | `{1000000000000.0, 0.0}` | `const MassUnit` | Equal to 1000000000000 kg |
| `exagram` (constant) | `{1000000000000000.0, 0.0}` | `const MassUnit` | Equal to 1e15 kg |
| `zettagram` (constant) | `{1.0e18, 0.0}` | `const MassUnit` | Equal to 1e18 kg |
| `yottagram` (constant) | `{1.0e21, 0.0}` | `const MassUnit` | Equal to 1e21 kg |
| `ronnagram` (constant) | `{1.0e24, 0.0}` | `const MassUnit` | Equal to 1e24 kg |
| `quettagram` (constant) | `{1.0e27, 0.0}` | `const MassUnit` | Equal to 1e27 kg |
| `tonne` (constant) | `{1000.0, 0.0}` | `const MassUnit` | Equal to 1000 kg |
| `metric_ton` (constant) | `{1000.0, 0.0}` | `const MassUnit` | Equal to 1000 kg |
| `quintal` (constant) | `{100.0, 0.0}` | `const MassUnit` | Equal to 100 kg |
| `grain` (constant) | `{0.00006479891, 0.0}` | `const MassUnit` | Equal to 6.479891e-05 kg |
| `dram` (constant) | `{0.0017718451953125, 0.0}` | `const MassUnit` | Equal to 0.001771845195 kg |
| `ounce` (constant) | `{0.028349523125, 0.0}` | `const MassUnit` | Equal to 0.02834952313 kg |
| `pound` (constant) | `{0.45359237, 0.0}` | `const MassUnit` | Equal to 0.45359237 kg |
| `stone` (constant) | `{6.35029318, 0.0}` | `const MassUnit` | Equal to 6.35029318 kg |
| `quarter_us` (constant) | `{11.33980925, 0.0}` | `const MassUnit` | Equal to 11.33980925 kg |
| `quarter_uk` (constant) | `{12.70058636, 0.0}` | `const MassUnit` | Equal to 12.70058636 kg |
| `hundredweight_us` (constant) | `{45.359237, 0.0}` | `const MassUnit` | Equal to 45.359237 kg |
| `hundredweight_uk` (constant) | `{50.80234544, 0.0}` | `const MassUnit` | Equal to 50.80234544 kg |
| `ton_us` (constant) | `{907.18474, 0.0}` | `const MassUnit` | Equal to 907.18474 kg |
| `ton_uk` (constant) | `{1016.0469088, 0.0}` | `const MassUnit` | Equal to 1016.046909 kg |
| `pennyweight` (constant) | `{0.00155517384, 0.0}` | `const MassUnit` | Equal to 0.00155517384 kg |
| `troy_ounce` (constant) | `{0.0311034768, 0.0}` | `const MassUnit` | Equal to 0.0311034768 kg |
| `troy_pound` (constant) | `{0.3732417216, 0.0}` | `const MassUnit` | Equal to 0.3732417216 kg |
| `scruple` (constant) | `{0.0012959782, 0.0}` | `const MassUnit` | Equal to 0.0012959782 kg |
| `drachm` (constant) | `{0.0038879346, 0.0}` | `const MassUnit` | Equal to 0.0038879346 kg |
| `dalton` (constant) | `{1.66053906892e-27, 0.0}` | `const MassUnit` | Equal to 1.660539069e-27 kg |
| `planck_mass` (constant) | `{2.176434e-8, 0.0}` | `const MassUnit` | Equal to 2.176434e-08 kg |
| `slug` (constant) |  | `const MassUnit` | Equal to 14.59390294 kg |
| `carat` (constant) | `{0.0002, 0.0}` | `const MassUnit` | Equal to 0.0002 kg |
| `pearl_grain` (constant) | `{0.00005, 0.0}` | `const MassUnit` | Equal to 5e-05 kg |

### `std::units::angle`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `radian` (constant) | `{1.0, 0.0}` | `const AngleUnit` | Equal to 1 rad |
| `degree` (constant) |  | `const AngleUnit` | Equal to 0.01745329252 rad |
| `gradian` (constant) |  | `const AngleUnit` | Equal to 0.01570796327 rad |
| `arcminute` (constant) |  | `const AngleUnit` | Equal to 0.0002908882087 rad |
| `arcsecond` (constant) |  | `const AngleUnit` | Equal to 4.848136811e-06 rad |
| `turn` (constant) |  | `const AngleUnit` | Equal to 6.283185307 rad |
| `revolution` (constant) |  | `const AngleUnit` | Equal to 6.283185307 rad |

### `std::units::temperature`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `kelvin` (constant) | `{1.0, 0.0}` | `const TemperatureUnit` | Equal to 1 K |
| `celsius` (constant) | `{1.0, 273.15}` | `const TemperaturePointUnit` | x of these is x + 273.15 K |
| `fahrenheit` (constant) |  | `const TemperaturePointUnit` | x of these is 0.5555555556·x + 255.3722222 K |
| `rankine` (constant) |  | `const TemperatureUnit` | Equal to 0.5555555556 K |
| `reaumur` (constant) | `{1.25, 273.15}` | `const TemperaturePointUnit` | x of these is 1.25·x + 273.15 K |
| `romer` (constant) |  | `const TemperaturePointUnit` | x of these is 1.904761905·x + 258.8642857 K |
| `delisle` (constant) |  | `const TemperaturePointUnit` | x of these is -0.6666666667·x + 373.15 K |
| `newton` (constant) |  | `const TemperaturePointUnit` | x of these is 3.03030303·x + 273.15 K |
| `kelvin_interval` (constant) | `{1.0, 0.0}` | `const TemperatureIntervalUnit` | Equal to 1 K |
| `celsius_interval` (constant) | `{1.0, 0.0}` | `const TemperatureIntervalUnit` | Equal to 1 K |
| `fahrenheit_interval` (constant) |  | `const TemperatureIntervalUnit` | Equal to 0.5555555556 K |

### `std::units::amount`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `mole` (constant) | `{1.0, 0.0}` | `const AmountUnit` | Equal to 1 mol |
| `quectomole` (constant) | `{1.0e-30, 0.0}` | `const AmountUnit` | Equal to 1e-30 mol |
| `rontomole` (constant) | `{1.0e-27, 0.0}` | `const AmountUnit` | Equal to 1e-27 mol |
| `yoctomole` (constant) | `{1.0e-24, 0.0}` | `const AmountUnit` | Equal to 1e-24 mol |
| `zeptomole` (constant) | `{1.0e-21, 0.0}` | `const AmountUnit` | Equal to 1e-21 mol |
| `attomole` (constant) | `{1.0e-18, 0.0}` | `const AmountUnit` | Equal to 1e-18 mol |
| `femtomole` (constant) | `{1.0e-15, 0.0}` | `const AmountUnit` | Equal to 1e-15 mol |
| `picomole` (constant) | `{1.0e-12, 0.0}` | `const AmountUnit` | Equal to 1e-12 mol |
| `nanomole` (constant) | `{1.0e-9, 0.0}` | `const AmountUnit` | Equal to 1e-09 mol |
| `micromole` (constant) | `{0.000001, 0.0}` | `const AmountUnit` | Equal to 1e-06 mol |
| `millimole` (constant) | `{0.001, 0.0}` | `const AmountUnit` | Equal to 0.001 mol |
| `centimole` (constant) | `{0.01, 0.0}` | `const AmountUnit` | Equal to 0.01 mol |
| `decimole` (constant) | `{0.1, 0.0}` | `const AmountUnit` | Equal to 0.1 mol |
| `decamole` (constant) | `{10.0, 0.0}` | `const AmountUnit` | Equal to 10 mol |
| `hectomole` (constant) | `{100.0, 0.0}` | `const AmountUnit` | Equal to 100 mol |
| `kilomole` (constant) | `{1000.0, 0.0}` | `const AmountUnit` | Equal to 1000 mol |
| `megamole` (constant) | `{1000000.0, 0.0}` | `const AmountUnit` | Equal to 1000000 mol |
| `gigamole` (constant) | `{1000000000.0, 0.0}` | `const AmountUnit` | Equal to 1000000000 mol |
| `teramole` (constant) | `{1000000000000.0, 0.0}` | `const AmountUnit` | Equal to 1000000000000 mol |
| `petamole` (constant) | `{1000000000000000.0, 0.0}` | `const AmountUnit` | Equal to 1e15 mol |
| `examole` (constant) | `{1.0e18, 0.0}` | `const AmountUnit` | Equal to 1e18 mol |
| `zettamole` (constant) | `{1.0e21, 0.0}` | `const AmountUnit` | Equal to 1e21 mol |
| `yottamole` (constant) | `{1.0e24, 0.0}` | `const AmountUnit` | Equal to 1e24 mol |
| `ronnamole` (constant) | `{1.0e27, 0.0}` | `const AmountUnit` | Equal to 1e27 mol |
| `quettamole` (constant) | `{1.0e30, 0.0}` | `const AmountUnit` | Equal to 1e30 mol |

### `std::units::area`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `square_meter` (constant) | `{1.0, 0.0}` | `const AreaUnit` | Equal to 1 m² |
| `square_quectometer` (constant) | `{1.0e-60, 0.0}` | `const AreaUnit` | Equal to 1e-60 m² |
| `square_rontometer` (constant) | `{1.0e-54, 0.0}` | `const AreaUnit` | Equal to 1e-54 m² |
| `square_yoctometer` (constant) | `{1.0e-48, 0.0}` | `const AreaUnit` | Equal to 1e-48 m² |
| `square_zeptometer` (constant) | `{1.0e-42, 0.0}` | `const AreaUnit` | Equal to 1e-42 m² |
| `square_attometer` (constant) | `{1.0e-36, 0.0}` | `const AreaUnit` | Equal to 1e-36 m² |
| `square_femtometer` (constant) | `{1.0e-30, 0.0}` | `const AreaUnit` | Equal to 1e-30 m² |
| `square_picometer` (constant) | `{1.0e-24, 0.0}` | `const AreaUnit` | Equal to 1e-24 m² |
| `square_nanometer` (constant) | `{1.0e-18, 0.0}` | `const AreaUnit` | Equal to 1e-18 m² |
| `square_micrometer` (constant) | `{1.0e-12, 0.0}` | `const AreaUnit` | Equal to 1e-12 m² |
| `square_millimeter` (constant) | `{0.000001, 0.0}` | `const AreaUnit` | Equal to 1e-06 m² |
| `square_centimeter` (constant) | `{0.0001, 0.0}` | `const AreaUnit` | Equal to 0.0001 m² |
| `square_decimeter` (constant) | `{0.01, 0.0}` | `const AreaUnit` | Equal to 0.01 m² |
| `square_decameter` (constant) | `{100.0, 0.0}` | `const AreaUnit` | Equal to 100 m² |
| `square_hectometer` (constant) | `{10000.0, 0.0}` | `const AreaUnit` | Equal to 10000 m² |
| `square_kilometer` (constant) | `{1000000.0, 0.0}` | `const AreaUnit` | Equal to 1000000 m² |
| `square_megameter` (constant) | `{1000000000000.0, 0.0}` | `const AreaUnit` | Equal to 1000000000000 m² |
| `square_gigameter` (constant) | `{1.0e18, 0.0}` | `const AreaUnit` | Equal to 1e18 m² |
| `square_terameter` (constant) | `{1.0e24, 0.0}` | `const AreaUnit` | Equal to 1e24 m² |
| `square_petameter` (constant) | `{1.0e30, 0.0}` | `const AreaUnit` | Equal to 1e30 m² |
| `square_exameter` (constant) | `{1.0e36, 0.0}` | `const AreaUnit` | Equal to 1e36 m² |
| `square_zettameter` (constant) | `{1.0e42, 0.0}` | `const AreaUnit` | Equal to 1e42 m² |
| `square_yottameter` (constant) | `{1.0e48, 0.0}` | `const AreaUnit` | Equal to 1e48 m² |
| `square_ronnameter` (constant) | `{1.0e54, 0.0}` | `const AreaUnit` | Equal to 1e54 m² |
| `square_quettameter` (constant) | `{1.0e60, 0.0}` | `const AreaUnit` | Equal to 1e60 m² |
| `square_foot` (constant) | `{0.09290304, 0.0}` | `const AreaUnit` | Equal to 0.09290304 m² |
| `square_inch` (constant) | `{0.00064516, 0.0}` | `const AreaUnit` | Equal to 0.00064516 m² |
| `square_yard` (constant) | `{0.83612736, 0.0}` | `const AreaUnit` | Equal to 0.83612736 m² |
| `square_mile` (constant) | `{2589988.110336, 0.0}` | `const AreaUnit` | Equal to 2589988.11 m² |
| `are` (constant) | `{100.0, 0.0}` | `const AreaUnit` | Equal to 100 m² |
| `hectare` (constant) | `{10000.0, 0.0}` | `const AreaUnit` | Equal to 10000 m² |
| `barn` (constant) | `{1.0e-28, 0.0}` | `const AreaUnit` | Equal to 1e-28 m² |
| `acre` (constant) | `{4046.8564224, 0.0}` | `const AreaUnit` | Equal to 4046.856422 m² |

### `std::units::volume`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `cubic_meter` (constant) | `{1.0, 0.0}` | `const VolumeUnit` | Equal to 1 m³ |
| `cubic_quectometer` (constant) | `{1.0e-90, 0.0}` | `const VolumeUnit` | Equal to 1e-90 m³ |
| `cubic_rontometer` (constant) | `{1.0e-81, 0.0}` | `const VolumeUnit` | Equal to 1e-81 m³ |
| `cubic_yoctometer` (constant) | `{1.0e-72, 0.0}` | `const VolumeUnit` | Equal to 1e-72 m³ |
| `cubic_zeptometer` (constant) | `{1.0e-63, 0.0}` | `const VolumeUnit` | Equal to 1e-63 m³ |
| `cubic_attometer` (constant) | `{1.0e-54, 0.0}` | `const VolumeUnit` | Equal to 1e-54 m³ |
| `cubic_femtometer` (constant) | `{1.0e-45, 0.0}` | `const VolumeUnit` | Equal to 1e-45 m³ |
| `cubic_picometer` (constant) | `{1.0e-36, 0.0}` | `const VolumeUnit` | Equal to 1e-36 m³ |
| `cubic_nanometer` (constant) | `{1.0e-27, 0.0}` | `const VolumeUnit` | Equal to 1e-27 m³ |
| `cubic_micrometer` (constant) | `{1.0e-18, 0.0}` | `const VolumeUnit` | Equal to 1e-18 m³ |
| `cubic_millimeter` (constant) | `{1.0e-9, 0.0}` | `const VolumeUnit` | Equal to 1e-09 m³ |
| `cubic_centimeter` (constant) | `{0.000001, 0.0}` | `const VolumeUnit` | Equal to 1e-06 m³ |
| `cubic_decimeter` (constant) | `{0.001, 0.0}` | `const VolumeUnit` | Equal to 0.001 m³ |
| `cubic_decameter` (constant) | `{1000.0, 0.0}` | `const VolumeUnit` | Equal to 1000 m³ |
| `cubic_hectometer` (constant) | `{1000000.0, 0.0}` | `const VolumeUnit` | Equal to 1000000 m³ |
| `cubic_kilometer` (constant) | `{1000000000.0, 0.0}` | `const VolumeUnit` | Equal to 1000000000 m³ |
| `cubic_megameter` (constant) | `{1.0e18, 0.0}` | `const VolumeUnit` | Equal to 1e18 m³ |
| `cubic_gigameter` (constant) | `{1.0e27, 0.0}` | `const VolumeUnit` | Equal to 1e27 m³ |
| `cubic_terameter` (constant) | `{1.0e36, 0.0}` | `const VolumeUnit` | Equal to 1e36 m³ |
| `cubic_petameter` (constant) | `{1.0e45, 0.0}` | `const VolumeUnit` | Equal to 1e45 m³ |
| `cubic_exameter` (constant) | `{1.0e54, 0.0}` | `const VolumeUnit` | Equal to 1e54 m³ |
| `cubic_zettameter` (constant) | `{1.0e63, 0.0}` | `const VolumeUnit` | Equal to 1e63 m³ |
| `cubic_yottameter` (constant) | `{1.0e72, 0.0}` | `const VolumeUnit` | Equal to 1e72 m³ |
| `cubic_ronnameter` (constant) | `{1.0e81, 0.0}` | `const VolumeUnit` | Equal to 1e81 m³ |
| `cubic_quettameter` (constant) | `{1.0e90, 0.0}` | `const VolumeUnit` | Equal to 1e90 m³ |
| `liter` (constant) | `{0.001, 0.0}` | `const VolumeUnit` | Equal to 0.001 m³ |
| `quectoliter` (constant) | `{1.0e-33, 0.0}` | `const VolumeUnit` | Equal to 1e-33 m³ |
| `rontoliter` (constant) | `{1.0e-30, 0.0}` | `const VolumeUnit` | Equal to 1e-30 m³ |
| `yoctoliter` (constant) | `{1.0e-27, 0.0}` | `const VolumeUnit` | Equal to 1e-27 m³ |
| `zeptoliter` (constant) | `{1.0e-24, 0.0}` | `const VolumeUnit` | Equal to 1e-24 m³ |
| `attoliter` (constant) | `{1.0e-21, 0.0}` | `const VolumeUnit` | Equal to 1e-21 m³ |
| `femtoliter` (constant) | `{1.0e-18, 0.0}` | `const VolumeUnit` | Equal to 1e-18 m³ |
| `picoliter` (constant) | `{1.0e-15, 0.0}` | `const VolumeUnit` | Equal to 1e-15 m³ |
| `nanoliter` (constant) | `{1.0e-12, 0.0}` | `const VolumeUnit` | Equal to 1e-12 m³ |
| `microliter` (constant) | `{1.0e-9, 0.0}` | `const VolumeUnit` | Equal to 1e-09 m³ |
| `milliliter` (constant) | `{0.000001, 0.0}` | `const VolumeUnit` | Equal to 1e-06 m³ |
| `centiliter` (constant) | `{0.00001, 0.0}` | `const VolumeUnit` | Equal to 1e-05 m³ |
| `deciliter` (constant) | `{0.0001, 0.0}` | `const VolumeUnit` | Equal to 0.0001 m³ |
| `decaliter` (constant) | `{0.01, 0.0}` | `const VolumeUnit` | Equal to 0.01 m³ |
| `hectoliter` (constant) | `{0.1, 0.0}` | `const VolumeUnit` | Equal to 0.1 m³ |
| `kiloliter` (constant) | `{1.0, 0.0}` | `const VolumeUnit` | Equal to 1 m³ |
| `megaliter` (constant) | `{1000.0, 0.0}` | `const VolumeUnit` | Equal to 1000 m³ |
| `gigaliter` (constant) | `{1000000.0, 0.0}` | `const VolumeUnit` | Equal to 1000000 m³ |
| `teraliter` (constant) | `{1000000000.0, 0.0}` | `const VolumeUnit` | Equal to 1000000000 m³ |
| `petaliter` (constant) | `{1000000000000.0, 0.0}` | `const VolumeUnit` | Equal to 1000000000000 m³ |
| `exaliter` (constant) | `{1000000000000000.0, 0.0}` | `const VolumeUnit` | Equal to 1e15 m³ |
| `zettaliter` (constant) | `{1.0e18, 0.0}` | `const VolumeUnit` | Equal to 1e18 m³ |
| `yottaliter` (constant) | `{1.0e21, 0.0}` | `const VolumeUnit` | Equal to 1e21 m³ |
| `ronnaliter` (constant) | `{1.0e24, 0.0}` | `const VolumeUnit` | Equal to 1e24 m³ |
| `quettaliter` (constant) | `{1.0e27, 0.0}` | `const VolumeUnit` | Equal to 1e27 m³ |
| `us_fluid_ounce` (constant) | `{0.0000295735295625, 0.0}` | `const VolumeUnit` | Equal to 2.957352956e-05 m³ |
| `us_tablespoon` (constant) | `{0.00001478676478125, 0.0}` | `const VolumeUnit` | Equal to 1.478676478e-05 m³ |
| `us_teaspoon` (constant) | `{0.00000492892159375, 0.0}` | `const VolumeUnit` | Equal to 4.928921594e-06 m³ |
| `us_cup` (constant) | `{0.0002365882365, 0.0}` | `const VolumeUnit` | Equal to 0.0002365882365 m³ |
| `us_pint` (constant) | `{0.000473176473, 0.0}` | `const VolumeUnit` | Equal to 0.000473176473 m³ |
| `us_quart` (constant) | `{0.000946352946, 0.0}` | `const VolumeUnit` | Equal to 0.000946352946 m³ |
| `us_gallon` (constant) | `{0.003785411784, 0.0}` | `const VolumeUnit` | Equal to 0.003785411784 m³ |
| `cubic_foot` (constant) | `{0.028316846592, 0.0}` | `const VolumeUnit` | Equal to 0.02831684659 m³ |
| `cubic_inch` (constant) | `{0.000016387064, 0.0}` | `const VolumeUnit` | Equal to 1.6387064e-05 m³ |
| `cubic_yard` (constant) | `{0.764554857984, 0.0}` | `const VolumeUnit` | Equal to 0.764554858 m³ |
| `imperial_fluid_ounce` (constant) | `{0.0000284130625, 0.0}` | `const VolumeUnit` | Equal to 2.84130625e-05 m³ |
| `imperial_tablespoon` (constant) | `{0.0000177581640625, 0.0}` | `const VolumeUnit` | Equal to 1.775816406e-05 m³ |
| `imperial_teaspoon` (constant) |  | `const VolumeUnit` | Equal to 5.919388021e-06 m³ |
| `imperial_cup` (constant) | `{0.000284130625, 0.0}` | `const VolumeUnit` | Equal to 0.000284130625 m³ |
| `imperial_pint` (constant) | `{0.00056826125, 0.0}` | `const VolumeUnit` | Equal to 0.00056826125 m³ |
| `imperial_quart` (constant) | `{0.0011365225, 0.0}` | `const VolumeUnit` | Equal to 0.0011365225 m³ |
| `imperial_gallon` (constant) | `{0.00454609, 0.0}` | `const VolumeUnit` | Equal to 0.00454609 m³ |
| `uk_fluid_ounce` (constant) | `{0.0000284130625, 0.0}` | `const VolumeUnit` | Equal to 2.84130625e-05 m³ |
| `uk_pint` (constant) | `{0.00056826125, 0.0}` | `const VolumeUnit` | Equal to 0.00056826125 m³ |
| `uk_quart` (constant) | `{0.0011365225, 0.0}` | `const VolumeUnit` | Equal to 0.0011365225 m³ |
| `uk_gallon` (constant) | `{0.00454609, 0.0}` | `const VolumeUnit` | Equal to 0.00454609 m³ |
| `oil_barrel` (constant) | `{0.158987294928, 0.0}` | `const VolumeUnit` | Equal to 0.1589872949 m³ |

### `std::units::velocity`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `meters_per_second` (constant) | `{1.0, 0.0}` | `const VelocityUnit` | Equal to 1 m/s |
| `quectometers_per_second` (constant) | `{1.0e-30, 0.0}` | `const VelocityUnit` | Equal to 1e-30 m/s |
| `rontometers_per_second` (constant) | `{1.0e-27, 0.0}` | `const VelocityUnit` | Equal to 1e-27 m/s |
| `yoctometers_per_second` (constant) | `{1.0e-24, 0.0}` | `const VelocityUnit` | Equal to 1e-24 m/s |
| `zeptometers_per_second` (constant) | `{1.0e-21, 0.0}` | `const VelocityUnit` | Equal to 1e-21 m/s |
| `attometers_per_second` (constant) | `{1.0e-18, 0.0}` | `const VelocityUnit` | Equal to 1e-18 m/s |
| `femtometers_per_second` (constant) | `{1.0e-15, 0.0}` | `const VelocityUnit` | Equal to 1e-15 m/s |
| `picometers_per_second` (constant) | `{1.0e-12, 0.0}` | `const VelocityUnit` | Equal to 1e-12 m/s |
| `nanometers_per_second` (constant) | `{1.0e-9, 0.0}` | `const VelocityUnit` | Equal to 1e-09 m/s |
| `micrometers_per_second` (constant) | `{0.000001, 0.0}` | `const VelocityUnit` | Equal to 1e-06 m/s |
| `millimeters_per_second` (constant) | `{0.001, 0.0}` | `const VelocityUnit` | Equal to 0.001 m/s |
| `centimeters_per_second` (constant) | `{0.01, 0.0}` | `const VelocityUnit` | Equal to 0.01 m/s |
| `decimeters_per_second` (constant) | `{0.1, 0.0}` | `const VelocityUnit` | Equal to 0.1 m/s |
| `decameters_per_second` (constant) | `{10.0, 0.0}` | `const VelocityUnit` | Equal to 10 m/s |
| `hectometers_per_second` (constant) | `{100.0, 0.0}` | `const VelocityUnit` | Equal to 100 m/s |
| `kilometers_per_second` (constant) | `{1000.0, 0.0}` | `const VelocityUnit` | Equal to 1000 m/s |
| `megameters_per_second` (constant) | `{1000000.0, 0.0}` | `const VelocityUnit` | Equal to 1000000 m/s |
| `gigameters_per_second` (constant) | `{1000000000.0, 0.0}` | `const VelocityUnit` | Equal to 1000000000 m/s |
| `terameters_per_second` (constant) | `{1000000000000.0, 0.0}` | `const VelocityUnit` | Equal to 1000000000000 m/s |
| `petameters_per_second` (constant) | `{1000000000000000.0, 0.0}` | `const VelocityUnit` | Equal to 1e15 m/s |
| `exameters_per_second` (constant) | `{1.0e18, 0.0}` | `const VelocityUnit` | Equal to 1e18 m/s |
| `zettameters_per_second` (constant) | `{1.0e21, 0.0}` | `const VelocityUnit` | Equal to 1e21 m/s |
| `yottameters_per_second` (constant) | `{1.0e24, 0.0}` | `const VelocityUnit` | Equal to 1e24 m/s |
| `ronnameters_per_second` (constant) | `{1.0e27, 0.0}` | `const VelocityUnit` | Equal to 1e27 m/s |
| `quettameters_per_second` (constant) | `{1.0e30, 0.0}` | `const VelocityUnit` | Equal to 1e30 m/s |
| `meters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 0.0002777777778 m/s |
| `quectometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-34 m/s |
| `rontometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-31 m/s |
| `yoctometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-28 m/s |
| `zeptometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-25 m/s |
| `attometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-22 m/s |
| `femtometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-19 m/s |
| `picometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-16 m/s |
| `nanometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-13 m/s |
| `micrometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-10 m/s |
| `millimeters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-07 m/s |
| `centimeters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-06 m/s |
| `decimeters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e-05 m/s |
| `decameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 0.002777777778 m/s |
| `hectometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 0.02777777778 m/s |
| `kilometers_per_hour` (constant) |  | `const VelocityUnit` | Equal to 0.2777777778 m/s |
| `megameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 277.7777778 m/s |
| `gigameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 277777.7778 m/s |
| `terameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 277777777.8 m/s |
| `petameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e11 m/s |
| `exameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e14 m/s |
| `zettameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e17 m/s |
| `yottameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e20 m/s |
| `ronnameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e23 m/s |
| `quettameters_per_hour` (constant) |  | `const VelocityUnit` | Equal to 2.777777778e26 m/s |
| `miles_per_hour` (constant) | `{0.44704, 0.0}` | `const VelocityUnit` | Equal to 0.44704 m/s |
| `feet_per_second` (constant) | `{0.3048, 0.0}` | `const VelocityUnit` | Equal to 0.3048 m/s |
| `knot` (constant) |  | `const VelocityUnit` | Equal to 0.5144444444 m/s |
| `light_speed` (constant) | `{299792458.0, 0.0}` | `const VelocityUnit` | Equal to 299792458 m/s |

### `std::units::acceleration`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `meters_per_second_squared` (constant) | `{1.0, 0.0}` | `const AccelerationUnit` | Equal to 1 m/s² |
| `quectometers_per_second_squared` (constant) | `{1.0e-30, 0.0}` | `const AccelerationUnit` | Equal to 1e-30 m/s² |
| `rontometers_per_second_squared` (constant) | `{1.0e-27, 0.0}` | `const AccelerationUnit` | Equal to 1e-27 m/s² |
| `yoctometers_per_second_squared` (constant) | `{1.0e-24, 0.0}` | `const AccelerationUnit` | Equal to 1e-24 m/s² |
| `zeptometers_per_second_squared` (constant) | `{1.0e-21, 0.0}` | `const AccelerationUnit` | Equal to 1e-21 m/s² |
| `attometers_per_second_squared` (constant) | `{1.0e-18, 0.0}` | `const AccelerationUnit` | Equal to 1e-18 m/s² |
| `femtometers_per_second_squared` (constant) | `{1.0e-15, 0.0}` | `const AccelerationUnit` | Equal to 1e-15 m/s² |
| `picometers_per_second_squared` (constant) | `{1.0e-12, 0.0}` | `const AccelerationUnit` | Equal to 1e-12 m/s² |
| `nanometers_per_second_squared` (constant) | `{1.0e-9, 0.0}` | `const AccelerationUnit` | Equal to 1e-09 m/s² |
| `micrometers_per_second_squared` (constant) | `{0.000001, 0.0}` | `const AccelerationUnit` | Equal to 1e-06 m/s² |
| `millimeters_per_second_squared` (constant) | `{0.001, 0.0}` | `const AccelerationUnit` | Equal to 0.001 m/s² |
| `centimeters_per_second_squared` (constant) | `{0.01, 0.0}` | `const AccelerationUnit` | Equal to 0.01 m/s² |
| `decimeters_per_second_squared` (constant) | `{0.1, 0.0}` | `const AccelerationUnit` | Equal to 0.1 m/s² |
| `decameters_per_second_squared` (constant) | `{10.0, 0.0}` | `const AccelerationUnit` | Equal to 10 m/s² |
| `hectometers_per_second_squared` (constant) | `{100.0, 0.0}` | `const AccelerationUnit` | Equal to 100 m/s² |
| `kilometers_per_second_squared` (constant) | `{1000.0, 0.0}` | `const AccelerationUnit` | Equal to 1000 m/s² |
| `megameters_per_second_squared` (constant) | `{1000000.0, 0.0}` | `const AccelerationUnit` | Equal to 1000000 m/s² |
| `gigameters_per_second_squared` (constant) | `{1000000000.0, 0.0}` | `const AccelerationUnit` | Equal to 1000000000 m/s² |
| `terameters_per_second_squared` (constant) | `{1000000000000.0, 0.0}` | `const AccelerationUnit` | Equal to 1000000000000 m/s² |
| `petameters_per_second_squared` (constant) | `{1000000000000000.0, 0.0}` | `const AccelerationUnit` | Equal to 1e15 m/s² |
| `exameters_per_second_squared` (constant) | `{1.0e18, 0.0}` | `const AccelerationUnit` | Equal to 1e18 m/s² |
| `zettameters_per_second_squared` (constant) | `{1.0e21, 0.0}` | `const AccelerationUnit` | Equal to 1e21 m/s² |
| `yottameters_per_second_squared` (constant) | `{1.0e24, 0.0}` | `const AccelerationUnit` | Equal to 1e24 m/s² |
| `ronnameters_per_second_squared` (constant) | `{1.0e27, 0.0}` | `const AccelerationUnit` | Equal to 1e27 m/s² |
| `quettameters_per_second_squared` (constant) | `{1.0e30, 0.0}` | `const AccelerationUnit` | Equal to 1e30 m/s² |
| `feet_per_second_squared` (constant) | `{0.3048, 0.0}` | `const AccelerationUnit` | Equal to 0.3048 m/s² |
| `gal` (constant) | `{0.01, 0.0}` | `const AccelerationUnit` | Equal to 0.01 m/s² |
| `standard_gravity` (constant) | `{9.80665, 0.0}` | `const AccelerationUnit` | Equal to 9.80665 m/s² |
| `g_force` | `(float: n)` | `AccelerationUnit` | Standard gravity, 9.80665 m/s² |

### `std::units::force`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `newton` (constant) | `{1.0, 0.0}` | `const ForceUnit` | Equal to 1 N |
| `quectonewton` (constant) | `{1.0e-30, 0.0}` | `const ForceUnit` | Equal to 1e-30 N |
| `rontonewton` (constant) | `{1.0e-27, 0.0}` | `const ForceUnit` | Equal to 1e-27 N |
| `yoctonewton` (constant) | `{1.0e-24, 0.0}` | `const ForceUnit` | Equal to 1e-24 N |
| `zeptonewton` (constant) | `{1.0e-21, 0.0}` | `const ForceUnit` | Equal to 1e-21 N |
| `attonewton` (constant) | `{1.0e-18, 0.0}` | `const ForceUnit` | Equal to 1e-18 N |
| `femtonewton` (constant) | `{1.0e-15, 0.0}` | `const ForceUnit` | Equal to 1e-15 N |
| `piconewton` (constant) | `{1.0e-12, 0.0}` | `const ForceUnit` | Equal to 1e-12 N |
| `nanonewton` (constant) | `{1.0e-9, 0.0}` | `const ForceUnit` | Equal to 1e-09 N |
| `micronewton` (constant) | `{0.000001, 0.0}` | `const ForceUnit` | Equal to 1e-06 N |
| `millinewton` (constant) | `{0.001, 0.0}` | `const ForceUnit` | Equal to 0.001 N |
| `centinewton` (constant) | `{0.01, 0.0}` | `const ForceUnit` | Equal to 0.01 N |
| `decinewton` (constant) | `{0.1, 0.0}` | `const ForceUnit` | Equal to 0.1 N |
| `decanewton` (constant) | `{10.0, 0.0}` | `const ForceUnit` | Equal to 10 N |
| `hectonewton` (constant) | `{100.0, 0.0}` | `const ForceUnit` | Equal to 100 N |
| `kilonewton` (constant) | `{1000.0, 0.0}` | `const ForceUnit` | Equal to 1000 N |
| `meganewton` (constant) | `{1000000.0, 0.0}` | `const ForceUnit` | Equal to 1000000 N |
| `giganewton` (constant) | `{1000000000.0, 0.0}` | `const ForceUnit` | Equal to 1000000000 N |
| `teranewton` (constant) | `{1000000000000.0, 0.0}` | `const ForceUnit` | Equal to 1000000000000 N |
| `petanewton` (constant) | `{1000000000000000.0, 0.0}` | `const ForceUnit` | Equal to 1e15 N |
| `exanewton` (constant) | `{1.0e18, 0.0}` | `const ForceUnit` | Equal to 1e18 N |
| `zettanewton` (constant) | `{1.0e21, 0.0}` | `const ForceUnit` | Equal to 1e21 N |
| `yottanewton` (constant) | `{1.0e24, 0.0}` | `const ForceUnit` | Equal to 1e24 N |
| `ronnanewton` (constant) | `{1.0e27, 0.0}` | `const ForceUnit` | Equal to 1e27 N |
| `quettanewton` (constant) | `{1.0e30, 0.0}` | `const ForceUnit` | Equal to 1e30 N |
| `dyne` (constant) | `{0.00001, 0.0}` | `const ForceUnit` | Equal to 1e-05 N |
| `gram_force` (constant) | `{0.00980665, 0.0}` | `const ForceUnit` | Equal to 0.00980665 N |
| `quectogram_force` (constant) | `{9.80665e-33, 0.0}` | `const ForceUnit` | Equal to 9.80665e-33 N |
| `rontogram_force` (constant) | `{9.80665e-30, 0.0}` | `const ForceUnit` | Equal to 9.80665e-30 N |
| `yoctogram_force` (constant) | `{9.80665e-27, 0.0}` | `const ForceUnit` | Equal to 9.80665e-27 N |
| `zeptogram_force` (constant) | `{9.80665e-24, 0.0}` | `const ForceUnit` | Equal to 9.80665e-24 N |
| `attogram_force` (constant) | `{9.80665e-21, 0.0}` | `const ForceUnit` | Equal to 9.80665e-21 N |
| `femtogram_force` (constant) | `{9.80665e-18, 0.0}` | `const ForceUnit` | Equal to 9.80665e-18 N |
| `picogram_force` (constant) | `{9.80665e-15, 0.0}` | `const ForceUnit` | Equal to 9.80665e-15 N |
| `nanogram_force` (constant) | `{9.80665e-12, 0.0}` | `const ForceUnit` | Equal to 9.80665e-12 N |
| `microgram_force` (constant) | `{9.80665e-9, 0.0}` | `const ForceUnit` | Equal to 9.80665e-09 N |
| `milligram_force` (constant) | `{0.00000980665, 0.0}` | `const ForceUnit` | Equal to 9.80665e-06 N |
| `centigram_force` (constant) | `{0.0000980665, 0.0}` | `const ForceUnit` | Equal to 9.80665e-05 N |
| `decigram_force` (constant) | `{0.000980665, 0.0}` | `const ForceUnit` | Equal to 0.000980665 N |
| `decagram_force` (constant) | `{0.0980665, 0.0}` | `const ForceUnit` | Equal to 0.0980665 N |
| `hectogram_force` (constant) | `{0.980665, 0.0}` | `const ForceUnit` | Equal to 0.980665 N |
| `kilogram_force` (constant) | `{9.80665, 0.0}` | `const ForceUnit` | Equal to 9.80665 N |
| `megagram_force` (constant) | `{9806.65, 0.0}` | `const ForceUnit` | Equal to 9806.65 N |
| `gigagram_force` (constant) | `{9806650.0, 0.0}` | `const ForceUnit` | Equal to 9806650 N |
| `teragram_force` (constant) | `{9806650000.0, 0.0}` | `const ForceUnit` | Equal to 9806650000 N |
| `petagram_force` (constant) | `{9806650000000.0, 0.0}` | `const ForceUnit` | Equal to 9806650000000 N |
| `exagram_force` (constant) | `{9806650000000000.0, 0.0}` | `const ForceUnit` | Equal to 9.80665e15 N |
| `zettagram_force` (constant) | `{9.80665e18, 0.0}` | `const ForceUnit` | Equal to 9.80665e18 N |
| `yottagram_force` (constant) | `{9.80665e21, 0.0}` | `const ForceUnit` | Equal to 9.80665e21 N |
| `ronnagram_force` (constant) | `{9.80665e24, 0.0}` | `const ForceUnit` | Equal to 9.80665e24 N |
| `quettagram_force` (constant) | `{9.80665e27, 0.0}` | `const ForceUnit` | Equal to 9.80665e27 N |
| `pound_force` (constant) | `{4.4482216152605, 0.0}` | `const ForceUnit` | Equal to 4.448221615 N |
| `poundal` (constant) | `{0.138254954376, 0.0}` | `const ForceUnit` | Equal to 0.1382549544 N |
| `sthene` (constant) | `{1000.0, 0.0}` | `const ForceUnit` | Equal to 1000 N |
| `ton_force` (constant) | `{9806.65, 0.0}` | `const ForceUnit` | Equal to 9806.65 N |

### `std::units::power`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `watt` (constant) | `{1.0, 0.0}` | `const PowerUnit` | Equal to 1 W |
| `quectowatt` (constant) | `{1.0e-30, 0.0}` | `const PowerUnit` | Equal to 1e-30 W |
| `rontowatt` (constant) | `{1.0e-27, 0.0}` | `const PowerUnit` | Equal to 1e-27 W |
| `yoctowatt` (constant) | `{1.0e-24, 0.0}` | `const PowerUnit` | Equal to 1e-24 W |
| `zeptowatt` (constant) | `{1.0e-21, 0.0}` | `const PowerUnit` | Equal to 1e-21 W |
| `attowatt` (constant) | `{1.0e-18, 0.0}` | `const PowerUnit` | Equal to 1e-18 W |
| `femtowatt` (constant) | `{1.0e-15, 0.0}` | `const PowerUnit` | Equal to 1e-15 W |
| `picowatt` (constant) | `{1.0e-12, 0.0}` | `const PowerUnit` | Equal to 1e-12 W |
| `nanowatt` (constant) | `{1.0e-9, 0.0}` | `const PowerUnit` | Equal to 1e-09 W |
| `microwatt` (constant) | `{0.000001, 0.0}` | `const PowerUnit` | Equal to 1e-06 W |
| `milliwatt` (constant) | `{0.001, 0.0}` | `const PowerUnit` | Equal to 0.001 W |
| `centiwatt` (constant) | `{0.01, 0.0}` | `const PowerUnit` | Equal to 0.01 W |
| `deciwatt` (constant) | `{0.1, 0.0}` | `const PowerUnit` | Equal to 0.1 W |
| `decawatt` (constant) | `{10.0, 0.0}` | `const PowerUnit` | Equal to 10 W |
| `hectowatt` (constant) | `{100.0, 0.0}` | `const PowerUnit` | Equal to 100 W |
| `kilowatt` (constant) | `{1000.0, 0.0}` | `const PowerUnit` | Equal to 1000 W |
| `megawatt` (constant) | `{1000000.0, 0.0}` | `const PowerUnit` | Equal to 1000000 W |
| `gigawatt` (constant) | `{1000000000.0, 0.0}` | `const PowerUnit` | Equal to 1000000000 W |
| `terawatt` (constant) | `{1000000000000.0, 0.0}` | `const PowerUnit` | Equal to 1000000000000 W |
| `petawatt` (constant) | `{1000000000000000.0, 0.0}` | `const PowerUnit` | Equal to 1e15 W |
| `exawatt` (constant) | `{1.0e18, 0.0}` | `const PowerUnit` | Equal to 1e18 W |
| `zettawatt` (constant) | `{1.0e21, 0.0}` | `const PowerUnit` | Equal to 1e21 W |
| `yottawatt` (constant) | `{1.0e24, 0.0}` | `const PowerUnit` | Equal to 1e24 W |
| `ronnawatt` (constant) | `{1.0e27, 0.0}` | `const PowerUnit` | Equal to 1e27 W |
| `quettawatt` (constant) | `{1.0e30, 0.0}` | `const PowerUnit` | Equal to 1e30 W |
| `horsepower` (constant) | `{745.69987158227022, 0.0}` | `const PowerUnit` | Equal to 745.6998716 W |
| `metric_horsepower` (constant) | `{735.49875, 0.0}` | `const PowerUnit` | Equal to 735.49875 W |
| `electric_horsepower` (constant) | `{746.0, 0.0}` | `const PowerUnit` | Equal to 746 W |

### `std::units::energy`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `joule` (constant) | `{1.0, 0.0}` | `const EnergyUnit` | Equal to 1 J |
| `quectojoule` (constant) | `{1.0e-30, 0.0}` | `const EnergyUnit` | Equal to 1e-30 J |
| `rontojoule` (constant) | `{1.0e-27, 0.0}` | `const EnergyUnit` | Equal to 1e-27 J |
| `yoctojoule` (constant) | `{1.0e-24, 0.0}` | `const EnergyUnit` | Equal to 1e-24 J |
| `zeptojoule` (constant) | `{1.0e-21, 0.0}` | `const EnergyUnit` | Equal to 1e-21 J |
| `attojoule` (constant) | `{1.0e-18, 0.0}` | `const EnergyUnit` | Equal to 1e-18 J |
| `femtojoule` (constant) | `{1.0e-15, 0.0}` | `const EnergyUnit` | Equal to 1e-15 J |
| `picojoule` (constant) | `{1.0e-12, 0.0}` | `const EnergyUnit` | Equal to 1e-12 J |
| `nanojoule` (constant) | `{1.0e-9, 0.0}` | `const EnergyUnit` | Equal to 1e-09 J |
| `microjoule` (constant) | `{0.000001, 0.0}` | `const EnergyUnit` | Equal to 1e-06 J |
| `millijoule` (constant) | `{0.001, 0.0}` | `const EnergyUnit` | Equal to 0.001 J |
| `centijoule` (constant) | `{0.01, 0.0}` | `const EnergyUnit` | Equal to 0.01 J |
| `decijoule` (constant) | `{0.1, 0.0}` | `const EnergyUnit` | Equal to 0.1 J |
| `decajoule` (constant) | `{10.0, 0.0}` | `const EnergyUnit` | Equal to 10 J |
| `hectojoule` (constant) | `{100.0, 0.0}` | `const EnergyUnit` | Equal to 100 J |
| `kilojoule` (constant) | `{1000.0, 0.0}` | `const EnergyUnit` | Equal to 1000 J |
| `megajoule` (constant) | `{1000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000 J |
| `gigajoule` (constant) | `{1000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000000 J |
| `terajoule` (constant) | `{1000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000000000 J |
| `petajoule` (constant) | `{1000000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1e15 J |
| `exajoule` (constant) | `{1.0e18, 0.0}` | `const EnergyUnit` | Equal to 1e18 J |
| `zettajoule` (constant) | `{1.0e21, 0.0}` | `const EnergyUnit` | Equal to 1e21 J |
| `yottajoule` (constant) | `{1.0e24, 0.0}` | `const EnergyUnit` | Equal to 1e24 J |
| `ronnajoule` (constant) | `{1.0e27, 0.0}` | `const EnergyUnit` | Equal to 1e27 J |
| `quettajoule` (constant) | `{1.0e30, 0.0}` | `const EnergyUnit` | Equal to 1e30 J |
| `watt_second` (constant) | `{1.0, 0.0}` | `const EnergyUnit` | Equal to 1 J |
| `quectowatt_second` (constant) | `{1.0e-30, 0.0}` | `const EnergyUnit` | Equal to 1e-30 J |
| `rontowatt_second` (constant) | `{1.0e-27, 0.0}` | `const EnergyUnit` | Equal to 1e-27 J |
| `yoctowatt_second` (constant) | `{1.0e-24, 0.0}` | `const EnergyUnit` | Equal to 1e-24 J |
| `zeptowatt_second` (constant) | `{1.0e-21, 0.0}` | `const EnergyUnit` | Equal to 1e-21 J |
| `attowatt_second` (constant) | `{1.0e-18, 0.0}` | `const EnergyUnit` | Equal to 1e-18 J |
| `femtowatt_second` (constant) | `{1.0e-15, 0.0}` | `const EnergyUnit` | Equal to 1e-15 J |
| `picowatt_second` (constant) | `{1.0e-12, 0.0}` | `const EnergyUnit` | Equal to 1e-12 J |
| `nanowatt_second` (constant) | `{1.0e-9, 0.0}` | `const EnergyUnit` | Equal to 1e-09 J |
| `microwatt_second` (constant) | `{0.000001, 0.0}` | `const EnergyUnit` | Equal to 1e-06 J |
| `milliwatt_second` (constant) | `{0.001, 0.0}` | `const EnergyUnit` | Equal to 0.001 J |
| `centiwatt_second` (constant) | `{0.01, 0.0}` | `const EnergyUnit` | Equal to 0.01 J |
| `deciwatt_second` (constant) | `{0.1, 0.0}` | `const EnergyUnit` | Equal to 0.1 J |
| `decawatt_second` (constant) | `{10.0, 0.0}` | `const EnergyUnit` | Equal to 10 J |
| `hectowatt_second` (constant) | `{100.0, 0.0}` | `const EnergyUnit` | Equal to 100 J |
| `kilowatt_second` (constant) | `{1000.0, 0.0}` | `const EnergyUnit` | Equal to 1000 J |
| `megawatt_second` (constant) | `{1000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000 J |
| `gigawatt_second` (constant) | `{1000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000000 J |
| `terawatt_second` (constant) | `{1000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1000000000000 J |
| `petawatt_second` (constant) | `{1000000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 1e15 J |
| `exawatt_second` (constant) | `{1.0e18, 0.0}` | `const EnergyUnit` | Equal to 1e18 J |
| `zettawatt_second` (constant) | `{1.0e21, 0.0}` | `const EnergyUnit` | Equal to 1e21 J |
| `yottawatt_second` (constant) | `{1.0e24, 0.0}` | `const EnergyUnit` | Equal to 1e24 J |
| `ronnawatt_second` (constant) | `{1.0e27, 0.0}` | `const EnergyUnit` | Equal to 1e27 J |
| `quettawatt_second` (constant) | `{1.0e30, 0.0}` | `const EnergyUnit` | Equal to 1e30 J |
| `watt_minute` (constant) | `{60.0, 0.0}` | `const EnergyUnit` | Equal to 60 J |
| `quectowatt_minute` (constant) | `{6.0e-29, 0.0}` | `const EnergyUnit` | Equal to 6e-29 J |
| `rontowatt_minute` (constant) | `{6.0e-26, 0.0}` | `const EnergyUnit` | Equal to 6e-26 J |
| `yoctowatt_minute` (constant) | `{6.0e-23, 0.0}` | `const EnergyUnit` | Equal to 6e-23 J |
| `zeptowatt_minute` (constant) | `{6.0e-20, 0.0}` | `const EnergyUnit` | Equal to 6e-20 J |
| `attowatt_minute` (constant) | `{6.0e-17, 0.0}` | `const EnergyUnit` | Equal to 6e-17 J |
| `femtowatt_minute` (constant) | `{6.0e-14, 0.0}` | `const EnergyUnit` | Equal to 6e-14 J |
| `picowatt_minute` (constant) | `{6.0e-11, 0.0}` | `const EnergyUnit` | Equal to 6e-11 J |
| `nanowatt_minute` (constant) | `{6.0e-8, 0.0}` | `const EnergyUnit` | Equal to 6e-08 J |
| `microwatt_minute` (constant) | `{0.00006, 0.0}` | `const EnergyUnit` | Equal to 6e-05 J |
| `milliwatt_minute` (constant) | `{0.06, 0.0}` | `const EnergyUnit` | Equal to 0.06 J |
| `centiwatt_minute` (constant) | `{0.6, 0.0}` | `const EnergyUnit` | Equal to 0.6 J |
| `deciwatt_minute` (constant) | `{6.0, 0.0}` | `const EnergyUnit` | Equal to 6 J |
| `decawatt_minute` (constant) | `{600.0, 0.0}` | `const EnergyUnit` | Equal to 600 J |
| `hectowatt_minute` (constant) | `{6000.0, 0.0}` | `const EnergyUnit` | Equal to 6000 J |
| `kilowatt_minute` (constant) | `{60000.0, 0.0}` | `const EnergyUnit` | Equal to 60000 J |
| `megawatt_minute` (constant) | `{60000000.0, 0.0}` | `const EnergyUnit` | Equal to 60000000 J |
| `gigawatt_minute` (constant) | `{60000000000.0, 0.0}` | `const EnergyUnit` | Equal to 60000000000 J |
| `terawatt_minute` (constant) | `{60000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 60000000000000 J |
| `petawatt_minute` (constant) | `{6.0e16, 0.0}` | `const EnergyUnit` | Equal to 6e16 J |
| `exawatt_minute` (constant) | `{6.0e19, 0.0}` | `const EnergyUnit` | Equal to 6e19 J |
| `zettawatt_minute` (constant) | `{6.0e22, 0.0}` | `const EnergyUnit` | Equal to 6e22 J |
| `yottawatt_minute` (constant) | `{6.0e25, 0.0}` | `const EnergyUnit` | Equal to 6e25 J |
| `ronnawatt_minute` (constant) | `{6.0e28, 0.0}` | `const EnergyUnit` | Equal to 6e28 J |
| `quettawatt_minute` (constant) | `{6.0e31, 0.0}` | `const EnergyUnit` | Equal to 6e31 J |
| `watt_hour` (constant) | `{3600.0, 0.0}` | `const EnergyUnit` | Equal to 3600 J |
| `quectowatt_hour` (constant) | `{3.6e-27, 0.0}` | `const EnergyUnit` | Equal to 3.6e-27 J |
| `rontowatt_hour` (constant) | `{3.6e-24, 0.0}` | `const EnergyUnit` | Equal to 3.6e-24 J |
| `yoctowatt_hour` (constant) | `{3.6e-21, 0.0}` | `const EnergyUnit` | Equal to 3.6e-21 J |
| `zeptowatt_hour` (constant) | `{3.6e-18, 0.0}` | `const EnergyUnit` | Equal to 3.6e-18 J |
| `attowatt_hour` (constant) | `{3.6e-15, 0.0}` | `const EnergyUnit` | Equal to 3.6e-15 J |
| `femtowatt_hour` (constant) | `{3.6e-12, 0.0}` | `const EnergyUnit` | Equal to 3.6e-12 J |
| `picowatt_hour` (constant) | `{3.6e-9, 0.0}` | `const EnergyUnit` | Equal to 3.6e-09 J |
| `nanowatt_hour` (constant) | `{0.0000036, 0.0}` | `const EnergyUnit` | Equal to 3.6e-06 J |
| `microwatt_hour` (constant) | `{0.0036, 0.0}` | `const EnergyUnit` | Equal to 0.0036 J |
| `milliwatt_hour` (constant) | `{3.6, 0.0}` | `const EnergyUnit` | Equal to 3.6 J |
| `centiwatt_hour` (constant) | `{36.0, 0.0}` | `const EnergyUnit` | Equal to 36 J |
| `deciwatt_hour` (constant) | `{360.0, 0.0}` | `const EnergyUnit` | Equal to 360 J |
| `decawatt_hour` (constant) | `{36000.0, 0.0}` | `const EnergyUnit` | Equal to 36000 J |
| `hectowatt_hour` (constant) | `{360000.0, 0.0}` | `const EnergyUnit` | Equal to 360000 J |
| `kilowatt_hour` (constant) | `{3600000.0, 0.0}` | `const EnergyUnit` | Equal to 3600000 J |
| `megawatt_hour` (constant) | `{3600000000.0, 0.0}` | `const EnergyUnit` | Equal to 3600000000 J |
| `gigawatt_hour` (constant) | `{3600000000000.0, 0.0}` | `const EnergyUnit` | Equal to 3600000000000 J |
| `terawatt_hour` (constant) | `{3600000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 3.6e15 J |
| `petawatt_hour` (constant) | `{3.6e18, 0.0}` | `const EnergyUnit` | Equal to 3.6e18 J |
| `exawatt_hour` (constant) | `{3.6e21, 0.0}` | `const EnergyUnit` | Equal to 3.6e21 J |
| `zettawatt_hour` (constant) | `{3.6e24, 0.0}` | `const EnergyUnit` | Equal to 3.6e24 J |
| `yottawatt_hour` (constant) | `{3.6e27, 0.0}` | `const EnergyUnit` | Equal to 3.6e27 J |
| `ronnawatt_hour` (constant) | `{3.6e30, 0.0}` | `const EnergyUnit` | Equal to 3.6e30 J |
| `quettawatt_hour` (constant) | `{3.6e33, 0.0}` | `const EnergyUnit` | Equal to 3.6e33 J |
| `erg` (constant) | `{1.0e-7, 0.0}` | `const EnergyUnit` | Equal to 1e-07 J |
| `quectoerg` (constant) | `{1.0e-37, 0.0}` | `const EnergyUnit` | Equal to 1e-37 J |
| `rontoerg` (constant) | `{1.0e-34, 0.0}` | `const EnergyUnit` | Equal to 1e-34 J |
| `yoctoerg` (constant) | `{1.0e-31, 0.0}` | `const EnergyUnit` | Equal to 1e-31 J |
| `zeptoerg` (constant) | `{1.0e-28, 0.0}` | `const EnergyUnit` | Equal to 1e-28 J |
| `attoerg` (constant) | `{1.0e-25, 0.0}` | `const EnergyUnit` | Equal to 1e-25 J |
| `femtoerg` (constant) | `{1.0e-22, 0.0}` | `const EnergyUnit` | Equal to 1e-22 J |
| `picoerg` (constant) | `{1.0e-19, 0.0}` | `const EnergyUnit` | Equal to 1e-19 J |
| `nanoerg` (constant) | `{1.0e-16, 0.0}` | `const EnergyUnit` | Equal to 1e-16 J |
| `microerg` (constant) | `{1.0e-13, 0.0}` | `const EnergyUnit` | Equal to 1e-13 J |
| `millierg` (constant) | `{1.0e-10, 0.0}` | `const EnergyUnit` | Equal to 1e-10 J |
| `centierg` (constant) | `{1.0e-9, 0.0}` | `const EnergyUnit` | Equal to 1e-09 J |
| `decierg` (constant) | `{1.0e-8, 0.0}` | `const EnergyUnit` | Equal to 1e-08 J |
| `decaerg` (constant) | `{0.000001, 0.0}` | `const EnergyUnit` | Equal to 1e-06 J |
| `hectoerg` (constant) | `{0.00001, 0.0}` | `const EnergyUnit` | Equal to 1e-05 J |
| `kiloerg` (constant) | `{0.0001, 0.0}` | `const EnergyUnit` | Equal to 0.0001 J |
| `megaerg` (constant) | `{0.1, 0.0}` | `const EnergyUnit` | Equal to 0.1 J |
| `gigaerg` (constant) | `{100.0, 0.0}` | `const EnergyUnit` | Equal to 100 J |
| `teraerg` (constant) | `{100000.0, 0.0}` | `const EnergyUnit` | Equal to 100000 J |
| `petaerg` (constant) | `{100000000.0, 0.0}` | `const EnergyUnit` | Equal to 100000000 J |
| `exaerg` (constant) | `{100000000000.0, 0.0}` | `const EnergyUnit` | Equal to 100000000000 J |
| `zettaerg` (constant) | `{100000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 100000000000000 J |
| `yottaerg` (constant) | `{1.0e17, 0.0}` | `const EnergyUnit` | Equal to 1e17 J |
| `ronnaerg` (constant) | `{1.0e20, 0.0}` | `const EnergyUnit` | Equal to 1e20 J |
| `quettaerg` (constant) | `{1.0e23, 0.0}` | `const EnergyUnit` | Equal to 1e23 J |
| `calorie` (constant) | `{4.1868, 0.0}` | `const EnergyUnit` | Equal to 4.1868 J |
| `quectocalorie` (constant) | `{4.1868e-30, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-30 J |
| `rontocalorie` (constant) | `{4.1868e-27, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-27 J |
| `yoctocalorie` (constant) | `{4.1868e-24, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-24 J |
| `zeptocalorie` (constant) | `{4.1868e-21, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-21 J |
| `attocalorie` (constant) | `{4.1868e-18, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-18 J |
| `femtocalorie` (constant) | `{4.1868e-15, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-15 J |
| `picocalorie` (constant) | `{4.1868e-12, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-12 J |
| `nanocalorie` (constant) | `{4.1868e-9, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-09 J |
| `microcalorie` (constant) | `{0.0000041868, 0.0}` | `const EnergyUnit` | Equal to 4.1868e-06 J |
| `millicalorie` (constant) | `{0.0041868, 0.0}` | `const EnergyUnit` | Equal to 0.0041868 J |
| `centicalorie` (constant) | `{0.041868, 0.0}` | `const EnergyUnit` | Equal to 0.041868 J |
| `decicalorie` (constant) | `{0.41868, 0.0}` | `const EnergyUnit` | Equal to 0.41868 J |
| `decacalorie` (constant) | `{41.868, 0.0}` | `const EnergyUnit` | Equal to 41.868 J |
| `hectocalorie` (constant) | `{418.68, 0.0}` | `const EnergyUnit` | Equal to 418.68 J |
| `kilocalorie` (constant) | `{4186.8, 0.0}` | `const EnergyUnit` | Equal to 4186.8 J |
| `megacalorie` (constant) | `{4186800.0, 0.0}` | `const EnergyUnit` | Equal to 4186800 J |
| `gigacalorie` (constant) | `{4186800000.0, 0.0}` | `const EnergyUnit` | Equal to 4186800000 J |
| `teracalorie` (constant) | `{4186800000000.0, 0.0}` | `const EnergyUnit` | Equal to 4186800000000 J |
| `petacalorie` (constant) | `{4186800000000000.0, 0.0}` | `const EnergyUnit` | Equal to 4.1868e15 J |
| `exacalorie` (constant) | `{4.1868e18, 0.0}` | `const EnergyUnit` | Equal to 4.1868e18 J |
| `zettacalorie` (constant) | `{4.1868e21, 0.0}` | `const EnergyUnit` | Equal to 4.1868e21 J |
| `yottacalorie` (constant) | `{4.1868e24, 0.0}` | `const EnergyUnit` | Equal to 4.1868e24 J |
| `ronnacalorie` (constant) | `{4.1868e27, 0.0}` | `const EnergyUnit` | Equal to 4.1868e27 J |
| `quettacalorie` (constant) | `{4.1868e30, 0.0}` | `const EnergyUnit` | Equal to 4.1868e30 J |
| `food_calorie` (constant) | `{4184.0, 0.0}` | `const EnergyUnit` | Equal to 4184 J |
| `calorie_thermochem` (constant) | `{4.184, 0.0}` | `const EnergyUnit` | Equal to 4.184 J |
| `quectocalorie_thermochem` (constant) | `{4.184e-30, 0.0}` | `const EnergyUnit` | Equal to 4.184e-30 J |
| `rontocalorie_thermochem` (constant) | `{4.184e-27, 0.0}` | `const EnergyUnit` | Equal to 4.184e-27 J |
| `yoctocalorie_thermochem` (constant) | `{4.184e-24, 0.0}` | `const EnergyUnit` | Equal to 4.184e-24 J |
| `zeptocalorie_thermochem` (constant) | `{4.184e-21, 0.0}` | `const EnergyUnit` | Equal to 4.184e-21 J |
| `attocalorie_thermochem` (constant) | `{4.184e-18, 0.0}` | `const EnergyUnit` | Equal to 4.184e-18 J |
| `femtocalorie_thermochem` (constant) | `{4.184e-15, 0.0}` | `const EnergyUnit` | Equal to 4.184e-15 J |
| `picocalorie_thermochem` (constant) | `{4.184e-12, 0.0}` | `const EnergyUnit` | Equal to 4.184e-12 J |
| `nanocalorie_thermochem` (constant) | `{4.184e-9, 0.0}` | `const EnergyUnit` | Equal to 4.184e-09 J |
| `microcalorie_thermochem` (constant) | `{0.000004184, 0.0}` | `const EnergyUnit` | Equal to 4.184e-06 J |
| `millicalorie_thermochem` (constant) | `{0.004184, 0.0}` | `const EnergyUnit` | Equal to 0.004184 J |
| `centicalorie_thermochem` (constant) | `{0.04184, 0.0}` | `const EnergyUnit` | Equal to 0.04184 J |
| `decicalorie_thermochem` (constant) | `{0.4184, 0.0}` | `const EnergyUnit` | Equal to 0.4184 J |
| `decacalorie_thermochem` (constant) | `{41.84, 0.0}` | `const EnergyUnit` | Equal to 41.84 J |
| `hectocalorie_thermochem` (constant) | `{418.4, 0.0}` | `const EnergyUnit` | Equal to 418.4 J |
| `kilocalorie_thermochem` (constant) | `{4184.0, 0.0}` | `const EnergyUnit` | Equal to 4184 J |
| `megacalorie_thermochem` (constant) | `{4184000.0, 0.0}` | `const EnergyUnit` | Equal to 4184000 J |
| `gigacalorie_thermochem` (constant) | `{4184000000.0, 0.0}` | `const EnergyUnit` | Equal to 4184000000 J |
| `teracalorie_thermochem` (constant) | `{4184000000000.0, 0.0}` | `const EnergyUnit` | Equal to 4184000000000 J |
| `petacalorie_thermochem` (constant) | `{4184000000000000.0, 0.0}` | `const EnergyUnit` | Equal to 4.184e15 J |
| `exacalorie_thermochem` (constant) | `{4.184e18, 0.0}` | `const EnergyUnit` | Equal to 4.184e18 J |
| `zettacalorie_thermochem` (constant) | `{4.184e21, 0.0}` | `const EnergyUnit` | Equal to 4.184e21 J |
| `yottacalorie_thermochem` (constant) | `{4.184e24, 0.0}` | `const EnergyUnit` | Equal to 4.184e24 J |
| `ronnacalorie_thermochem` (constant) | `{4.184e27, 0.0}` | `const EnergyUnit` | Equal to 4.184e27 J |
| `quettacalorie_thermochem` (constant) | `{4.184e30, 0.0}` | `const EnergyUnit` | Equal to 4.184e30 J |
| `btu` (constant) | `{1055.05585262, 0.0}` | `const EnergyUnit` | Equal to 1055.055853 J |
| `therm` (constant) | `{105505585.262, 0.0}` | `const EnergyUnit` | Equal to 105505585.3 J |
| `electronvolt` (constant) | `{1.602176634e-19, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-19 J |
| `quectoelectronvolt` (constant) | `{1.602176634e-49, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-49 J |
| `rontoelectronvolt` (constant) | `{1.602176634e-46, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-46 J |
| `yoctoelectronvolt` (constant) | `{1.602176634e-43, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-43 J |
| `zeptoelectronvolt` (constant) | `{1.602176634e-40, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-40 J |
| `attoelectronvolt` (constant) | `{1.602176634e-37, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-37 J |
| `femtoelectronvolt` (constant) | `{1.602176634e-34, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-34 J |
| `picoelectronvolt` (constant) | `{1.602176634e-31, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-31 J |
| `nanoelectronvolt` (constant) | `{1.602176634e-28, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-28 J |
| `microelectronvolt` (constant) | `{1.602176634e-25, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-25 J |
| `millielectronvolt` (constant) | `{1.602176634e-22, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-22 J |
| `centielectronvolt` (constant) | `{1.602176634e-21, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-21 J |
| `decielectronvolt` (constant) | `{1.602176634e-20, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-20 J |
| `decaelectronvolt` (constant) | `{1.602176634e-18, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-18 J |
| `hectoelectronvolt` (constant) | `{1.602176634e-17, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-17 J |
| `kiloelectronvolt` (constant) | `{1.602176634e-16, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-16 J |
| `megaelectronvolt` (constant) | `{1.602176634e-13, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-13 J |
| `gigaelectronvolt` (constant) | `{1.602176634e-10, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-10 J |
| `teraelectronvolt` (constant) | `{1.602176634e-7, 0.0}` | `const EnergyUnit` | Equal to 1.602176634e-07 J |
| `petaelectronvolt` (constant) | `{0.0001602176634, 0.0}` | `const EnergyUnit` | Equal to 0.0001602176634 J |
| `exaelectronvolt` (constant) | `{0.1602176634, 0.0}` | `const EnergyUnit` | Equal to 0.1602176634 J |
| `zettaelectronvolt` (constant) | `{160.2176634, 0.0}` | `const EnergyUnit` | Equal to 160.2176634 J |
| `yottaelectronvolt` (constant) | `{160217.6634, 0.0}` | `const EnergyUnit` | Equal to 160217.6634 J |
| `ronnaelectronvolt` (constant) | `{160217663.4, 0.0}` | `const EnergyUnit` | Equal to 160217663.4 J |
| `quettaelectronvolt` (constant) | `{160217663400.0, 0.0}` | `const EnergyUnit` | Equal to 160217663400 J |
| `foot_pound_force` (constant) | `{1.3558179483314004, 0.0}` | `const EnergyUnit` | Equal to 1.355817948 J |
| `foot_poundal` (constant) | `{0.0421401100938048, 0.0}` | `const EnergyUnit` | Equal to 0.04214011009 J |
| `inch_pound_force` (constant) | `{0.1129848290276167, 0.0}` | `const EnergyUnit` | Equal to 0.112984829 J |

### `std::units::torque`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `newton_meter` (constant) | `{1.0, 0.0}` | `const TorqueUnit` | Equal to 1 N·m |
| `pound_foot` (constant) | `{1.3558179483314004, 0.0}` | `const TorqueUnit` | Equal to 1.355817948 N·m |
| `pound_inch` (constant) | `{0.1129848290276167, 0.0}` | `const TorqueUnit` | Equal to 0.112984829 N·m |

### `std::units::pressure`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `pascal_` (constant) | `{1.0, 0.0}` | `const PressureUnit` | Equal to 1 Pa |
| `quectopascal_` (constant) | `{1.0e-30, 0.0}` | `const PressureUnit` | Equal to 1e-30 Pa |
| `rontopascal_` (constant) | `{1.0e-27, 0.0}` | `const PressureUnit` | Equal to 1e-27 Pa |
| `yoctopascal_` (constant) | `{1.0e-24, 0.0}` | `const PressureUnit` | Equal to 1e-24 Pa |
| `zeptopascal_` (constant) | `{1.0e-21, 0.0}` | `const PressureUnit` | Equal to 1e-21 Pa |
| `attopascal_` (constant) | `{1.0e-18, 0.0}` | `const PressureUnit` | Equal to 1e-18 Pa |
| `femtopascal_` (constant) | `{1.0e-15, 0.0}` | `const PressureUnit` | Equal to 1e-15 Pa |
| `picopascal_` (constant) | `{1.0e-12, 0.0}` | `const PressureUnit` | Equal to 1e-12 Pa |
| `nanopascal_` (constant) | `{1.0e-9, 0.0}` | `const PressureUnit` | Equal to 1e-09 Pa |
| `micropascal_` (constant) | `{0.000001, 0.0}` | `const PressureUnit` | Equal to 1e-06 Pa |
| `millipascal_` (constant) | `{0.001, 0.0}` | `const PressureUnit` | Equal to 0.001 Pa |
| `centipascal_` (constant) | `{0.01, 0.0}` | `const PressureUnit` | Equal to 0.01 Pa |
| `decipascal_` (constant) | `{0.1, 0.0}` | `const PressureUnit` | Equal to 0.1 Pa |
| `decapascal_` (constant) | `{10.0, 0.0}` | `const PressureUnit` | Equal to 10 Pa |
| `hectopascal_` (constant) | `{100.0, 0.0}` | `const PressureUnit` | Equal to 100 Pa |
| `kilopascal_` (constant) | `{1000.0, 0.0}` | `const PressureUnit` | Equal to 1000 Pa |
| `megapascal_` (constant) | `{1000000.0, 0.0}` | `const PressureUnit` | Equal to 1000000 Pa |
| `gigapascal_` (constant) | `{1000000000.0, 0.0}` | `const PressureUnit` | Equal to 1000000000 Pa |
| `terapascal_` (constant) | `{1000000000000.0, 0.0}` | `const PressureUnit` | Equal to 1000000000000 Pa |
| `petapascal_` (constant) | `{1000000000000000.0, 0.0}` | `const PressureUnit` | Equal to 1e15 Pa |
| `exapascal_` (constant) | `{1.0e18, 0.0}` | `const PressureUnit` | Equal to 1e18 Pa |
| `zettapascal_` (constant) | `{1.0e21, 0.0}` | `const PressureUnit` | Equal to 1e21 Pa |
| `yottapascal_` (constant) | `{1.0e24, 0.0}` | `const PressureUnit` | Equal to 1e24 Pa |
| `ronnapascal_` (constant) | `{1.0e27, 0.0}` | `const PressureUnit` | Equal to 1e27 Pa |
| `quettapascal_` (constant) | `{1.0e30, 0.0}` | `const PressureUnit` | Equal to 1e30 Pa |
| `bar` (constant) | `{100000.0, 0.0}` | `const PressureUnit` | Equal to 100000 Pa |
| `quectobar` (constant) | `{1.0e-25, 0.0}` | `const PressureUnit` | Equal to 1e-25 Pa |
| `rontobar` (constant) | `{1.0e-22, 0.0}` | `const PressureUnit` | Equal to 1e-22 Pa |
| `yoctobar` (constant) | `{1.0e-19, 0.0}` | `const PressureUnit` | Equal to 1e-19 Pa |
| `zeptobar` (constant) | `{1.0e-16, 0.0}` | `const PressureUnit` | Equal to 1e-16 Pa |
| `attobar` (constant) | `{1.0e-13, 0.0}` | `const PressureUnit` | Equal to 1e-13 Pa |
| `femtobar` (constant) | `{1.0e-10, 0.0}` | `const PressureUnit` | Equal to 1e-10 Pa |
| `picobar` (constant) | `{1.0e-7, 0.0}` | `const PressureUnit` | Equal to 1e-07 Pa |
| `nanobar` (constant) | `{0.0001, 0.0}` | `const PressureUnit` | Equal to 0.0001 Pa |
| `microbar` (constant) | `{0.1, 0.0}` | `const PressureUnit` | Equal to 0.1 Pa |
| `millibar` (constant) | `{100.0, 0.0}` | `const PressureUnit` | Equal to 100 Pa |
| `centibar` (constant) | `{1000.0, 0.0}` | `const PressureUnit` | Equal to 1000 Pa |
| `decibar` (constant) | `{10000.0, 0.0}` | `const PressureUnit` | Equal to 10000 Pa |
| `decabar` (constant) | `{1000000.0, 0.0}` | `const PressureUnit` | Equal to 1000000 Pa |
| `hectobar` (constant) | `{10000000.0, 0.0}` | `const PressureUnit` | Equal to 10000000 Pa |
| `kilobar` (constant) | `{100000000.0, 0.0}` | `const PressureUnit` | Equal to 100000000 Pa |
| `megabar` (constant) | `{100000000000.0, 0.0}` | `const PressureUnit` | Equal to 100000000000 Pa |
| `gigabar` (constant) | `{100000000000000.0, 0.0}` | `const PressureUnit` | Equal to 100000000000000 Pa |
| `terabar` (constant) | `{1.0e17, 0.0}` | `const PressureUnit` | Equal to 1e17 Pa |
| `petabar` (constant) | `{1.0e20, 0.0}` | `const PressureUnit` | Equal to 1e20 Pa |
| `exabar` (constant) | `{1.0e23, 0.0}` | `const PressureUnit` | Equal to 1e23 Pa |
| `zettabar` (constant) | `{1.0e26, 0.0}` | `const PressureUnit` | Equal to 1e26 Pa |
| `yottabar` (constant) | `{1.0e29, 0.0}` | `const PressureUnit` | Equal to 1e29 Pa |
| `ronnabar` (constant) | `{1.0e32, 0.0}` | `const PressureUnit` | Equal to 1e32 Pa |
| `quettabar` (constant) | `{1.0e35, 0.0}` | `const PressureUnit` | Equal to 1e35 Pa |
| `atmosphere` (constant) | `{101325.0, 0.0}` | `const PressureUnit` | Equal to 101325 Pa |
| `torr` (constant) |  | `const PressureUnit` | Equal to 133.3223684 Pa |
| `mmHg` (constant) | `{133.322387415, 0.0}` | `const PressureUnit` | Equal to 133.3223874 Pa |
| `psi` (constant) |  | `const PressureUnit` | Equal to 6894.757293 Pa |

### `std::units::frequency`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `hertz` (constant) | `{1.0, 0.0}` | `const FrequencyUnit` | Equal to 1 Hz |
| `quectohertz` (constant) | `{1.0e-30, 0.0}` | `const FrequencyUnit` | Equal to 1e-30 Hz |
| `rontohertz` (constant) | `{1.0e-27, 0.0}` | `const FrequencyUnit` | Equal to 1e-27 Hz |
| `yoctohertz` (constant) | `{1.0e-24, 0.0}` | `const FrequencyUnit` | Equal to 1e-24 Hz |
| `zeptohertz` (constant) | `{1.0e-21, 0.0}` | `const FrequencyUnit` | Equal to 1e-21 Hz |
| `attohertz` (constant) | `{1.0e-18, 0.0}` | `const FrequencyUnit` | Equal to 1e-18 Hz |
| `femtohertz` (constant) | `{1.0e-15, 0.0}` | `const FrequencyUnit` | Equal to 1e-15 Hz |
| `picohertz` (constant) | `{1.0e-12, 0.0}` | `const FrequencyUnit` | Equal to 1e-12 Hz |
| `nanohertz` (constant) | `{1.0e-9, 0.0}` | `const FrequencyUnit` | Equal to 1e-09 Hz |
| `microhertz` (constant) | `{0.000001, 0.0}` | `const FrequencyUnit` | Equal to 1e-06 Hz |
| `millihertz` (constant) | `{0.001, 0.0}` | `const FrequencyUnit` | Equal to 0.001 Hz |
| `centihertz` (constant) | `{0.01, 0.0}` | `const FrequencyUnit` | Equal to 0.01 Hz |
| `decihertz` (constant) | `{0.1, 0.0}` | `const FrequencyUnit` | Equal to 0.1 Hz |
| `decahertz` (constant) | `{10.0, 0.0}` | `const FrequencyUnit` | Equal to 10 Hz |
| `hectohertz` (constant) | `{100.0, 0.0}` | `const FrequencyUnit` | Equal to 100 Hz |
| `kilohertz` (constant) | `{1000.0, 0.0}` | `const FrequencyUnit` | Equal to 1000 Hz |
| `megahertz` (constant) | `{1000000.0, 0.0}` | `const FrequencyUnit` | Equal to 1000000 Hz |
| `gigahertz` (constant) | `{1000000000.0, 0.0}` | `const FrequencyUnit` | Equal to 1000000000 Hz |
| `terahertz` (constant) | `{1000000000000.0, 0.0}` | `const FrequencyUnit` | Equal to 1000000000000 Hz |
| `petahertz` (constant) | `{1000000000000000.0, 0.0}` | `const FrequencyUnit` | Equal to 1e15 Hz |
| `exahertz` (constant) | `{1.0e18, 0.0}` | `const FrequencyUnit` | Equal to 1e18 Hz |
| `zettahertz` (constant) | `{1.0e21, 0.0}` | `const FrequencyUnit` | Equal to 1e21 Hz |
| `yottahertz` (constant) | `{1.0e24, 0.0}` | `const FrequencyUnit` | Equal to 1e24 Hz |
| `ronnahertz` (constant) | `{1.0e27, 0.0}` | `const FrequencyUnit` | Equal to 1e27 Hz |
| `quettahertz` (constant) | `{1.0e30, 0.0}` | `const FrequencyUnit` | Equal to 1e30 Hz |
| `rpm` (constant) |  | `const FrequencyUnit` | Equal to 0.01666666667 Hz |
| `bpm` (constant) |  | `const FrequencyUnit` | Equal to 0.01666666667 Hz |
| `period_second` (constant) | `{1.0}` | `const KindReciprocalUnit<kind::frequency>` | Once per second, a frequency written as its period |
| `period_minute` (constant) | `{60.0}` | `const KindReciprocalUnit<kind::frequency>` | Once per minute |
| `period_hour` (constant) | `{3600.0}` | `const KindReciprocalUnit<kind::frequency>` | Once per hour |
| `period_day` (constant) | `{86400.0}` | `const KindReciprocalUnit<kind::frequency>` | Once per day |

### `std::units::momentum`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `kilogram_meter_per_second` (constant) | `{1.0, 0.0}` | `const MomentumUnit` | Equal to 1 kg·m/s |
| `gram_centimeter_per_second` (constant) | `{0.00001, 0.0}` | `const MomentumUnit` | Equal to 1e-05 kg·m/s |

### `std::units::impulse`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `newton_second` (constant) | `{1.0, 0.0}` | `const ImpulseUnit` | Equal to 1 N·s |
| `pound_force_second` (constant) | `{4.4482216152605, 0.0}` | `const ImpulseUnit` | Equal to 4.448221615 N·s |

### `std::units::current`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `ampere` (constant) | `{1.0, 0.0}` | `const CurrentUnit` | Equal to 1 A |
| `quectoampere` (constant) | `{1.0e-30, 0.0}` | `const CurrentUnit` | Equal to 1e-30 A |
| `rontoampere` (constant) | `{1.0e-27, 0.0}` | `const CurrentUnit` | Equal to 1e-27 A |
| `yoctoampere` (constant) | `{1.0e-24, 0.0}` | `const CurrentUnit` | Equal to 1e-24 A |
| `zeptoampere` (constant) | `{1.0e-21, 0.0}` | `const CurrentUnit` | Equal to 1e-21 A |
| `attoampere` (constant) | `{1.0e-18, 0.0}` | `const CurrentUnit` | Equal to 1e-18 A |
| `femtoampere` (constant) | `{1.0e-15, 0.0}` | `const CurrentUnit` | Equal to 1e-15 A |
| `picoampere` (constant) | `{1.0e-12, 0.0}` | `const CurrentUnit` | Equal to 1e-12 A |
| `nanoampere` (constant) | `{1.0e-9, 0.0}` | `const CurrentUnit` | Equal to 1e-09 A |
| `microampere` (constant) | `{0.000001, 0.0}` | `const CurrentUnit` | Equal to 1e-06 A |
| `milliampere` (constant) | `{0.001, 0.0}` | `const CurrentUnit` | Equal to 0.001 A |
| `centiampere` (constant) | `{0.01, 0.0}` | `const CurrentUnit` | Equal to 0.01 A |
| `deciampere` (constant) | `{0.1, 0.0}` | `const CurrentUnit` | Equal to 0.1 A |
| `decaampere` (constant) | `{10.0, 0.0}` | `const CurrentUnit` | Equal to 10 A |
| `hectoampere` (constant) | `{100.0, 0.0}` | `const CurrentUnit` | Equal to 100 A |
| `kiloampere` (constant) | `{1000.0, 0.0}` | `const CurrentUnit` | Equal to 1000 A |
| `megaampere` (constant) | `{1000000.0, 0.0}` | `const CurrentUnit` | Equal to 1000000 A |
| `gigaampere` (constant) | `{1000000000.0, 0.0}` | `const CurrentUnit` | Equal to 1000000000 A |
| `teraampere` (constant) | `{1000000000000.0, 0.0}` | `const CurrentUnit` | Equal to 1000000000000 A |
| `petaampere` (constant) | `{1000000000000000.0, 0.0}` | `const CurrentUnit` | Equal to 1e15 A |
| `exaampere` (constant) | `{1.0e18, 0.0}` | `const CurrentUnit` | Equal to 1e18 A |
| `zettaampere` (constant) | `{1.0e21, 0.0}` | `const CurrentUnit` | Equal to 1e21 A |
| `yottaampere` (constant) | `{1.0e24, 0.0}` | `const CurrentUnit` | Equal to 1e24 A |
| `ronnaampere` (constant) | `{1.0e27, 0.0}` | `const CurrentUnit` | Equal to 1e27 A |
| `quettaampere` (constant) | `{1.0e30, 0.0}` | `const CurrentUnit` | Equal to 1e30 A |
| `abampere` (constant) | `{10.0, 0.0}` | `const CurrentUnit` | Equal to 10 A |
| `biot` (constant) | `{10.0, 0.0}` | `const CurrentUnit` | Equal to 10 A |
| `statampere` (constant) |  | `const CurrentUnit` | Equal to 3.335640952e-10 A |

### `std::units::charge`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `coulomb` (constant) | `{1.0, 0.0}` | `const ChargeUnit` | Equal to 1 C |
| `quectocoulomb` (constant) | `{1.0e-30, 0.0}` | `const ChargeUnit` | Equal to 1e-30 C |
| `rontocoulomb` (constant) | `{1.0e-27, 0.0}` | `const ChargeUnit` | Equal to 1e-27 C |
| `yoctocoulomb` (constant) | `{1.0e-24, 0.0}` | `const ChargeUnit` | Equal to 1e-24 C |
| `zeptocoulomb` (constant) | `{1.0e-21, 0.0}` | `const ChargeUnit` | Equal to 1e-21 C |
| `attocoulomb` (constant) | `{1.0e-18, 0.0}` | `const ChargeUnit` | Equal to 1e-18 C |
| `femtocoulomb` (constant) | `{1.0e-15, 0.0}` | `const ChargeUnit` | Equal to 1e-15 C |
| `picocoulomb` (constant) | `{1.0e-12, 0.0}` | `const ChargeUnit` | Equal to 1e-12 C |
| `nanocoulomb` (constant) | `{1.0e-9, 0.0}` | `const ChargeUnit` | Equal to 1e-09 C |
| `microcoulomb` (constant) | `{0.000001, 0.0}` | `const ChargeUnit` | Equal to 1e-06 C |
| `millicoulomb` (constant) | `{0.001, 0.0}` | `const ChargeUnit` | Equal to 0.001 C |
| `centicoulomb` (constant) | `{0.01, 0.0}` | `const ChargeUnit` | Equal to 0.01 C |
| `decicoulomb` (constant) | `{0.1, 0.0}` | `const ChargeUnit` | Equal to 0.1 C |
| `decacoulomb` (constant) | `{10.0, 0.0}` | `const ChargeUnit` | Equal to 10 C |
| `hectocoulomb` (constant) | `{100.0, 0.0}` | `const ChargeUnit` | Equal to 100 C |
| `kilocoulomb` (constant) | `{1000.0, 0.0}` | `const ChargeUnit` | Equal to 1000 C |
| `megacoulomb` (constant) | `{1000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000 C |
| `gigacoulomb` (constant) | `{1000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000000 C |
| `teracoulomb` (constant) | `{1000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000000000 C |
| `petacoulomb` (constant) | `{1000000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1e15 C |
| `exacoulomb` (constant) | `{1.0e18, 0.0}` | `const ChargeUnit` | Equal to 1e18 C |
| `zettacoulomb` (constant) | `{1.0e21, 0.0}` | `const ChargeUnit` | Equal to 1e21 C |
| `yottacoulomb` (constant) | `{1.0e24, 0.0}` | `const ChargeUnit` | Equal to 1e24 C |
| `ronnacoulomb` (constant) | `{1.0e27, 0.0}` | `const ChargeUnit` | Equal to 1e27 C |
| `quettacoulomb` (constant) | `{1.0e30, 0.0}` | `const ChargeUnit` | Equal to 1e30 C |
| `ampere_second` (constant) | `{1.0, 0.0}` | `const ChargeUnit` | Equal to 1 C |
| `quectoampere_second` (constant) | `{1.0e-30, 0.0}` | `const ChargeUnit` | Equal to 1e-30 C |
| `rontoampere_second` (constant) | `{1.0e-27, 0.0}` | `const ChargeUnit` | Equal to 1e-27 C |
| `yoctoampere_second` (constant) | `{1.0e-24, 0.0}` | `const ChargeUnit` | Equal to 1e-24 C |
| `zeptoampere_second` (constant) | `{1.0e-21, 0.0}` | `const ChargeUnit` | Equal to 1e-21 C |
| `attoampere_second` (constant) | `{1.0e-18, 0.0}` | `const ChargeUnit` | Equal to 1e-18 C |
| `femtoampere_second` (constant) | `{1.0e-15, 0.0}` | `const ChargeUnit` | Equal to 1e-15 C |
| `picoampere_second` (constant) | `{1.0e-12, 0.0}` | `const ChargeUnit` | Equal to 1e-12 C |
| `nanoampere_second` (constant) | `{1.0e-9, 0.0}` | `const ChargeUnit` | Equal to 1e-09 C |
| `microampere_second` (constant) | `{0.000001, 0.0}` | `const ChargeUnit` | Equal to 1e-06 C |
| `milliampere_second` (constant) | `{0.001, 0.0}` | `const ChargeUnit` | Equal to 0.001 C |
| `centiampere_second` (constant) | `{0.01, 0.0}` | `const ChargeUnit` | Equal to 0.01 C |
| `deciampere_second` (constant) | `{0.1, 0.0}` | `const ChargeUnit` | Equal to 0.1 C |
| `decaampere_second` (constant) | `{10.0, 0.0}` | `const ChargeUnit` | Equal to 10 C |
| `hectoampere_second` (constant) | `{100.0, 0.0}` | `const ChargeUnit` | Equal to 100 C |
| `kiloampere_second` (constant) | `{1000.0, 0.0}` | `const ChargeUnit` | Equal to 1000 C |
| `megaampere_second` (constant) | `{1000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000 C |
| `gigaampere_second` (constant) | `{1000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000000 C |
| `teraampere_second` (constant) | `{1000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1000000000000 C |
| `petaampere_second` (constant) | `{1000000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 1e15 C |
| `exaampere_second` (constant) | `{1.0e18, 0.0}` | `const ChargeUnit` | Equal to 1e18 C |
| `zettaampere_second` (constant) | `{1.0e21, 0.0}` | `const ChargeUnit` | Equal to 1e21 C |
| `yottaampere_second` (constant) | `{1.0e24, 0.0}` | `const ChargeUnit` | Equal to 1e24 C |
| `ronnaampere_second` (constant) | `{1.0e27, 0.0}` | `const ChargeUnit` | Equal to 1e27 C |
| `quettaampere_second` (constant) | `{1.0e30, 0.0}` | `const ChargeUnit` | Equal to 1e30 C |
| `ampere_minute` (constant) | `{60.0, 0.0}` | `const ChargeUnit` | Equal to 60 C |
| `quectoampere_minute` (constant) | `{6.0e-29, 0.0}` | `const ChargeUnit` | Equal to 6e-29 C |
| `rontoampere_minute` (constant) | `{6.0e-26, 0.0}` | `const ChargeUnit` | Equal to 6e-26 C |
| `yoctoampere_minute` (constant) | `{6.0e-23, 0.0}` | `const ChargeUnit` | Equal to 6e-23 C |
| `zeptoampere_minute` (constant) | `{6.0e-20, 0.0}` | `const ChargeUnit` | Equal to 6e-20 C |
| `attoampere_minute` (constant) | `{6.0e-17, 0.0}` | `const ChargeUnit` | Equal to 6e-17 C |
| `femtoampere_minute` (constant) | `{6.0e-14, 0.0}` | `const ChargeUnit` | Equal to 6e-14 C |
| `picoampere_minute` (constant) | `{6.0e-11, 0.0}` | `const ChargeUnit` | Equal to 6e-11 C |
| `nanoampere_minute` (constant) | `{6.0e-8, 0.0}` | `const ChargeUnit` | Equal to 6e-08 C |
| `microampere_minute` (constant) | `{0.00006, 0.0}` | `const ChargeUnit` | Equal to 6e-05 C |
| `milliampere_minute` (constant) | `{0.06, 0.0}` | `const ChargeUnit` | Equal to 0.06 C |
| `centiampere_minute` (constant) | `{0.6, 0.0}` | `const ChargeUnit` | Equal to 0.6 C |
| `deciampere_minute` (constant) | `{6.0, 0.0}` | `const ChargeUnit` | Equal to 6 C |
| `decaampere_minute` (constant) | `{600.0, 0.0}` | `const ChargeUnit` | Equal to 600 C |
| `hectoampere_minute` (constant) | `{6000.0, 0.0}` | `const ChargeUnit` | Equal to 6000 C |
| `kiloampere_minute` (constant) | `{60000.0, 0.0}` | `const ChargeUnit` | Equal to 60000 C |
| `megaampere_minute` (constant) | `{60000000.0, 0.0}` | `const ChargeUnit` | Equal to 60000000 C |
| `gigaampere_minute` (constant) | `{60000000000.0, 0.0}` | `const ChargeUnit` | Equal to 60000000000 C |
| `teraampere_minute` (constant) | `{60000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 60000000000000 C |
| `petaampere_minute` (constant) | `{6.0e16, 0.0}` | `const ChargeUnit` | Equal to 6e16 C |
| `exaampere_minute` (constant) | `{6.0e19, 0.0}` | `const ChargeUnit` | Equal to 6e19 C |
| `zettaampere_minute` (constant) | `{6.0e22, 0.0}` | `const ChargeUnit` | Equal to 6e22 C |
| `yottaampere_minute` (constant) | `{6.0e25, 0.0}` | `const ChargeUnit` | Equal to 6e25 C |
| `ronnaampere_minute` (constant) | `{6.0e28, 0.0}` | `const ChargeUnit` | Equal to 6e28 C |
| `quettaampere_minute` (constant) | `{6.0e31, 0.0}` | `const ChargeUnit` | Equal to 6e31 C |
| `ampere_hour` (constant) | `{3600.0, 0.0}` | `const ChargeUnit` | Equal to 3600 C |
| `quectoampere_hour` (constant) | `{3.6e-27, 0.0}` | `const ChargeUnit` | Equal to 3.6e-27 C |
| `rontoampere_hour` (constant) | `{3.6e-24, 0.0}` | `const ChargeUnit` | Equal to 3.6e-24 C |
| `yoctoampere_hour` (constant) | `{3.6e-21, 0.0}` | `const ChargeUnit` | Equal to 3.6e-21 C |
| `zeptoampere_hour` (constant) | `{3.6e-18, 0.0}` | `const ChargeUnit` | Equal to 3.6e-18 C |
| `attoampere_hour` (constant) | `{3.6e-15, 0.0}` | `const ChargeUnit` | Equal to 3.6e-15 C |
| `femtoampere_hour` (constant) | `{3.6e-12, 0.0}` | `const ChargeUnit` | Equal to 3.6e-12 C |
| `picoampere_hour` (constant) | `{3.6e-9, 0.0}` | `const ChargeUnit` | Equal to 3.6e-09 C |
| `nanoampere_hour` (constant) | `{0.0000036, 0.0}` | `const ChargeUnit` | Equal to 3.6e-06 C |
| `microampere_hour` (constant) | `{0.0036, 0.0}` | `const ChargeUnit` | Equal to 0.0036 C |
| `milliampere_hour` (constant) | `{3.6, 0.0}` | `const ChargeUnit` | Equal to 3.6 C |
| `centiampere_hour` (constant) | `{36.0, 0.0}` | `const ChargeUnit` | Equal to 36 C |
| `deciampere_hour` (constant) | `{360.0, 0.0}` | `const ChargeUnit` | Equal to 360 C |
| `decaampere_hour` (constant) | `{36000.0, 0.0}` | `const ChargeUnit` | Equal to 36000 C |
| `hectoampere_hour` (constant) | `{360000.0, 0.0}` | `const ChargeUnit` | Equal to 360000 C |
| `kiloampere_hour` (constant) | `{3600000.0, 0.0}` | `const ChargeUnit` | Equal to 3600000 C |
| `megaampere_hour` (constant) | `{3600000000.0, 0.0}` | `const ChargeUnit` | Equal to 3600000000 C |
| `gigaampere_hour` (constant) | `{3600000000000.0, 0.0}` | `const ChargeUnit` | Equal to 3600000000000 C |
| `teraampere_hour` (constant) | `{3600000000000000.0, 0.0}` | `const ChargeUnit` | Equal to 3.6e15 C |
| `petaampere_hour` (constant) | `{3.6e18, 0.0}` | `const ChargeUnit` | Equal to 3.6e18 C |
| `exaampere_hour` (constant) | `{3.6e21, 0.0}` | `const ChargeUnit` | Equal to 3.6e21 C |
| `zettaampere_hour` (constant) | `{3.6e24, 0.0}` | `const ChargeUnit` | Equal to 3.6e24 C |
| `yottaampere_hour` (constant) | `{3.6e27, 0.0}` | `const ChargeUnit` | Equal to 3.6e27 C |
| `ronnaampere_hour` (constant) | `{3.6e30, 0.0}` | `const ChargeUnit` | Equal to 3.6e30 C |
| `quettaampere_hour` (constant) | `{3.6e33, 0.0}` | `const ChargeUnit` | Equal to 3.6e33 C |
| `faraday` (constant) | `{96485.3321233100184, 0.0}` | `const ChargeUnit` | Equal to 96485.33212 C |
| `elementary` (constant) | `{1.602176634e-19, 0.0}` | `const ChargeUnit` | Equal to 1.602176634e-19 C |
| `abcoulomb` (constant) | `{10.0, 0.0}` | `const ChargeUnit` | Equal to 10 C |
| `statcoulomb` (constant) |  | `const ChargeUnit` | Equal to 3.335640952e-10 C |

### `std::units::voltage`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `volt` (constant) | `{1.0, 0.0}` | `const VoltageUnit` | Equal to 1 V |
| `quectovolt` (constant) | `{1.0e-30, 0.0}` | `const VoltageUnit` | Equal to 1e-30 V |
| `rontovolt` (constant) | `{1.0e-27, 0.0}` | `const VoltageUnit` | Equal to 1e-27 V |
| `yoctovolt` (constant) | `{1.0e-24, 0.0}` | `const VoltageUnit` | Equal to 1e-24 V |
| `zeptovolt` (constant) | `{1.0e-21, 0.0}` | `const VoltageUnit` | Equal to 1e-21 V |
| `attovolt` (constant) | `{1.0e-18, 0.0}` | `const VoltageUnit` | Equal to 1e-18 V |
| `femtovolt` (constant) | `{1.0e-15, 0.0}` | `const VoltageUnit` | Equal to 1e-15 V |
| `picovolt` (constant) | `{1.0e-12, 0.0}` | `const VoltageUnit` | Equal to 1e-12 V |
| `nanovolt` (constant) | `{1.0e-9, 0.0}` | `const VoltageUnit` | Equal to 1e-09 V |
| `microvolt` (constant) | `{0.000001, 0.0}` | `const VoltageUnit` | Equal to 1e-06 V |
| `millivolt` (constant) | `{0.001, 0.0}` | `const VoltageUnit` | Equal to 0.001 V |
| `centivolt` (constant) | `{0.01, 0.0}` | `const VoltageUnit` | Equal to 0.01 V |
| `decivolt` (constant) | `{0.1, 0.0}` | `const VoltageUnit` | Equal to 0.1 V |
| `decavolt` (constant) | `{10.0, 0.0}` | `const VoltageUnit` | Equal to 10 V |
| `hectovolt` (constant) | `{100.0, 0.0}` | `const VoltageUnit` | Equal to 100 V |
| `kilovolt` (constant) | `{1000.0, 0.0}` | `const VoltageUnit` | Equal to 1000 V |
| `megavolt` (constant) | `{1000000.0, 0.0}` | `const VoltageUnit` | Equal to 1000000 V |
| `gigavolt` (constant) | `{1000000000.0, 0.0}` | `const VoltageUnit` | Equal to 1000000000 V |
| `teravolt` (constant) | `{1000000000000.0, 0.0}` | `const VoltageUnit` | Equal to 1000000000000 V |
| `petavolt` (constant) | `{1000000000000000.0, 0.0}` | `const VoltageUnit` | Equal to 1e15 V |
| `exavolt` (constant) | `{1.0e18, 0.0}` | `const VoltageUnit` | Equal to 1e18 V |
| `zettavolt` (constant) | `{1.0e21, 0.0}` | `const VoltageUnit` | Equal to 1e21 V |
| `yottavolt` (constant) | `{1.0e24, 0.0}` | `const VoltageUnit` | Equal to 1e24 V |
| `ronnavolt` (constant) | `{1.0e27, 0.0}` | `const VoltageUnit` | Equal to 1e27 V |
| `quettavolt` (constant) | `{1.0e30, 0.0}` | `const VoltageUnit` | Equal to 1e30 V |
| `abvolt` (constant) | `{1.0e-8, 0.0}` | `const VoltageUnit` | Equal to 1e-08 V |
| `statvolt` (constant) | `{299.792458, 0.0}` | `const VoltageUnit` | Equal to 299.792458 V |

### `std::units::resistance`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `ohm` (constant) | `{1.0, 0.0}` | `const ResistanceUnit` | Equal to 1 Ω |
| `quectoohm` (constant) | `{1.0e-30, 0.0}` | `const ResistanceUnit` | Equal to 1e-30 Ω |
| `rontoohm` (constant) | `{1.0e-27, 0.0}` | `const ResistanceUnit` | Equal to 1e-27 Ω |
| `yoctoohm` (constant) | `{1.0e-24, 0.0}` | `const ResistanceUnit` | Equal to 1e-24 Ω |
| `zeptoohm` (constant) | `{1.0e-21, 0.0}` | `const ResistanceUnit` | Equal to 1e-21 Ω |
| `attoohm` (constant) | `{1.0e-18, 0.0}` | `const ResistanceUnit` | Equal to 1e-18 Ω |
| `femtoohm` (constant) | `{1.0e-15, 0.0}` | `const ResistanceUnit` | Equal to 1e-15 Ω |
| `picoohm` (constant) | `{1.0e-12, 0.0}` | `const ResistanceUnit` | Equal to 1e-12 Ω |
| `nanoohm` (constant) | `{1.0e-9, 0.0}` | `const ResistanceUnit` | Equal to 1e-09 Ω |
| `microohm` (constant) | `{0.000001, 0.0}` | `const ResistanceUnit` | Equal to 1e-06 Ω |
| `milliohm` (constant) | `{0.001, 0.0}` | `const ResistanceUnit` | Equal to 0.001 Ω |
| `centiohm` (constant) | `{0.01, 0.0}` | `const ResistanceUnit` | Equal to 0.01 Ω |
| `deciohm` (constant) | `{0.1, 0.0}` | `const ResistanceUnit` | Equal to 0.1 Ω |
| `decaohm` (constant) | `{10.0, 0.0}` | `const ResistanceUnit` | Equal to 10 Ω |
| `hectoohm` (constant) | `{100.0, 0.0}` | `const ResistanceUnit` | Equal to 100 Ω |
| `kiloohm` (constant) | `{1000.0, 0.0}` | `const ResistanceUnit` | Equal to 1000 Ω |
| `megaohm` (constant) | `{1000000.0, 0.0}` | `const ResistanceUnit` | Equal to 1000000 Ω |
| `gigaohm` (constant) | `{1000000000.0, 0.0}` | `const ResistanceUnit` | Equal to 1000000000 Ω |
| `teraohm` (constant) | `{1000000000000.0, 0.0}` | `const ResistanceUnit` | Equal to 1000000000000 Ω |
| `petaohm` (constant) | `{1000000000000000.0, 0.0}` | `const ResistanceUnit` | Equal to 1e15 Ω |
| `exaohm` (constant) | `{1.0e18, 0.0}` | `const ResistanceUnit` | Equal to 1e18 Ω |
| `zettaohm` (constant) | `{1.0e21, 0.0}` | `const ResistanceUnit` | Equal to 1e21 Ω |
| `yottaohm` (constant) | `{1.0e24, 0.0}` | `const ResistanceUnit` | Equal to 1e24 Ω |
| `ronnaohm` (constant) | `{1.0e27, 0.0}` | `const ResistanceUnit` | Equal to 1e27 Ω |
| `quettaohm` (constant) | `{1.0e30, 0.0}` | `const ResistanceUnit` | Equal to 1e30 Ω |
| `abohm` (constant) | `{1.0e-9, 0.0}` | `const ResistanceUnit` | Equal to 1e-09 Ω |
| `statohm` (constant) | `{89875517.873681764, 0.0}` | `const ResistanceUnit` | Equal to 89875517.87 Ω |

### `std::units::capacitance`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `farad` (constant) | `{1.0, 0.0}` | `const CapacitanceUnit` | Equal to 1 F |
| `quectofarad` (constant) | `{1.0e-30, 0.0}` | `const CapacitanceUnit` | Equal to 1e-30 F |
| `rontofarad` (constant) | `{1.0e-27, 0.0}` | `const CapacitanceUnit` | Equal to 1e-27 F |
| `yoctofarad` (constant) | `{1.0e-24, 0.0}` | `const CapacitanceUnit` | Equal to 1e-24 F |
| `zeptofarad` (constant) | `{1.0e-21, 0.0}` | `const CapacitanceUnit` | Equal to 1e-21 F |
| `attofarad` (constant) | `{1.0e-18, 0.0}` | `const CapacitanceUnit` | Equal to 1e-18 F |
| `femtofarad` (constant) | `{1.0e-15, 0.0}` | `const CapacitanceUnit` | Equal to 1e-15 F |
| `picofarad` (constant) | `{1.0e-12, 0.0}` | `const CapacitanceUnit` | Equal to 1e-12 F |
| `nanofarad` (constant) | `{1.0e-9, 0.0}` | `const CapacitanceUnit` | Equal to 1e-09 F |
| `microfarad` (constant) | `{0.000001, 0.0}` | `const CapacitanceUnit` | Equal to 1e-06 F |
| `millifarad` (constant) | `{0.001, 0.0}` | `const CapacitanceUnit` | Equal to 0.001 F |
| `centifarad` (constant) | `{0.01, 0.0}` | `const CapacitanceUnit` | Equal to 0.01 F |
| `decifarad` (constant) | `{0.1, 0.0}` | `const CapacitanceUnit` | Equal to 0.1 F |
| `decafarad` (constant) | `{10.0, 0.0}` | `const CapacitanceUnit` | Equal to 10 F |
| `hectofarad` (constant) | `{100.0, 0.0}` | `const CapacitanceUnit` | Equal to 100 F |
| `kilofarad` (constant) | `{1000.0, 0.0}` | `const CapacitanceUnit` | Equal to 1000 F |
| `megafarad` (constant) | `{1000000.0, 0.0}` | `const CapacitanceUnit` | Equal to 1000000 F |
| `gigafarad` (constant) | `{1000000000.0, 0.0}` | `const CapacitanceUnit` | Equal to 1000000000 F |
| `terafarad` (constant) | `{1000000000000.0, 0.0}` | `const CapacitanceUnit` | Equal to 1000000000000 F |
| `petafarad` (constant) | `{1000000000000000.0, 0.0}` | `const CapacitanceUnit` | Equal to 1e15 F |
| `exafarad` (constant) | `{1.0e18, 0.0}` | `const CapacitanceUnit` | Equal to 1e18 F |
| `zettafarad` (constant) | `{1.0e21, 0.0}` | `const CapacitanceUnit` | Equal to 1e21 F |
| `yottafarad` (constant) | `{1.0e24, 0.0}` | `const CapacitanceUnit` | Equal to 1e24 F |
| `ronnafarad` (constant) | `{1.0e27, 0.0}` | `const CapacitanceUnit` | Equal to 1e27 F |
| `quettafarad` (constant) | `{1.0e30, 0.0}` | `const CapacitanceUnit` | Equal to 1e30 F |

### `std::units::radiation`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `gray` (constant) | `{1.0, 0.0}` | `const AbsorbedDoseUnit` | Equal to 1 Gy |
| `sievert` (constant) | `{1.0, 0.0}` | `const EquivalentDoseUnit` | Equal to 1 Sv |
| `rad` (constant) | `{0.01, 0.0}` | `const AbsorbedDoseUnit` | Equal to 0.01 Gy |
| `rem` (constant) | `{0.01, 0.0}` | `const EquivalentDoseUnit` | Equal to 0.01 Sv |
| `becquerel` (constant) | `{1.0, 0.0}` | `const ActivityUnit` | Equal to 1 Bq |
| `curie` (constant) | `{37000000000.0, 0.0}` | `const ActivityUnit` | Equal to 37000000000 Bq |
| `rutherford` (constant) | `{1000000.0, 0.0}` | `const ActivityUnit` | Equal to 1000000 Bq |

### `std::units::density`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `gram_per_cubic_meter` (constant) | `{0.001, 0.0}` | `const Density3DUnit` | Equal to 0.001 kg/m³ |
| `quectogram_per_cubic_meter` (constant) | `{1.0e-33, 0.0}` | `const Density3DUnit` | Equal to 1e-33 kg/m³ |
| `rontogram_per_cubic_meter` (constant) | `{1.0e-30, 0.0}` | `const Density3DUnit` | Equal to 1e-30 kg/m³ |
| `yoctogram_per_cubic_meter` (constant) | `{1.0e-27, 0.0}` | `const Density3DUnit` | Equal to 1e-27 kg/m³ |
| `zeptogram_per_cubic_meter` (constant) | `{1.0e-24, 0.0}` | `const Density3DUnit` | Equal to 1e-24 kg/m³ |
| `attogram_per_cubic_meter` (constant) | `{1.0e-21, 0.0}` | `const Density3DUnit` | Equal to 1e-21 kg/m³ |
| `femtogram_per_cubic_meter` (constant) | `{1.0e-18, 0.0}` | `const Density3DUnit` | Equal to 1e-18 kg/m³ |
| `picogram_per_cubic_meter` (constant) | `{1.0e-15, 0.0}` | `const Density3DUnit` | Equal to 1e-15 kg/m³ |
| `nanogram_per_cubic_meter` (constant) | `{1.0e-12, 0.0}` | `const Density3DUnit` | Equal to 1e-12 kg/m³ |
| `microgram_per_cubic_meter` (constant) | `{1.0e-9, 0.0}` | `const Density3DUnit` | Equal to 1e-09 kg/m³ |
| `milligram_per_cubic_meter` (constant) | `{0.000001, 0.0}` | `const Density3DUnit` | Equal to 1e-06 kg/m³ |
| `centigram_per_cubic_meter` (constant) | `{0.00001, 0.0}` | `const Density3DUnit` | Equal to 1e-05 kg/m³ |
| `decigram_per_cubic_meter` (constant) | `{0.0001, 0.0}` | `const Density3DUnit` | Equal to 0.0001 kg/m³ |
| `decagram_per_cubic_meter` (constant) | `{0.01, 0.0}` | `const Density3DUnit` | Equal to 0.01 kg/m³ |
| `hectogram_per_cubic_meter` (constant) | `{0.1, 0.0}` | `const Density3DUnit` | Equal to 0.1 kg/m³ |
| `kilogram_per_cubic_meter` (constant) | `{1.0, 0.0}` | `const Density3DUnit` | Equal to 1 kg/m³ |
| `megagram_per_cubic_meter` (constant) | `{1000.0, 0.0}` | `const Density3DUnit` | Equal to 1000 kg/m³ |
| `gigagram_per_cubic_meter` (constant) | `{1000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000 kg/m³ |
| `teragram_per_cubic_meter` (constant) | `{1000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000 kg/m³ |
| `petagram_per_cubic_meter` (constant) | `{1000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000000 kg/m³ |
| `exagram_per_cubic_meter` (constant) | `{1000000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1e15 kg/m³ |
| `zettagram_per_cubic_meter` (constant) | `{1.0e18, 0.0}` | `const Density3DUnit` | Equal to 1e18 kg/m³ |
| `yottagram_per_cubic_meter` (constant) | `{1.0e21, 0.0}` | `const Density3DUnit` | Equal to 1e21 kg/m³ |
| `ronnagram_per_cubic_meter` (constant) | `{1.0e24, 0.0}` | `const Density3DUnit` | Equal to 1e24 kg/m³ |
| `quettagram_per_cubic_meter` (constant) | `{1.0e27, 0.0}` | `const Density3DUnit` | Equal to 1e27 kg/m³ |
| `gram_per_cubic_centimeter` (constant) | `{1000.0, 0.0}` | `const Density3DUnit` | Equal to 1000 kg/m³ |
| `quectogram_per_cubic_centimeter` (constant) | `{1.0e-27, 0.0}` | `const Density3DUnit` | Equal to 1e-27 kg/m³ |
| `rontogram_per_cubic_centimeter` (constant) | `{1.0e-24, 0.0}` | `const Density3DUnit` | Equal to 1e-24 kg/m³ |
| `yoctogram_per_cubic_centimeter` (constant) | `{1.0e-21, 0.0}` | `const Density3DUnit` | Equal to 1e-21 kg/m³ |
| `zeptogram_per_cubic_centimeter` (constant) | `{1.0e-18, 0.0}` | `const Density3DUnit` | Equal to 1e-18 kg/m³ |
| `attogram_per_cubic_centimeter` (constant) | `{1.0e-15, 0.0}` | `const Density3DUnit` | Equal to 1e-15 kg/m³ |
| `femtogram_per_cubic_centimeter` (constant) | `{1.0e-12, 0.0}` | `const Density3DUnit` | Equal to 1e-12 kg/m³ |
| `picogram_per_cubic_centimeter` (constant) | `{1.0e-9, 0.0}` | `const Density3DUnit` | Equal to 1e-09 kg/m³ |
| `nanogram_per_cubic_centimeter` (constant) | `{0.000001, 0.0}` | `const Density3DUnit` | Equal to 1e-06 kg/m³ |
| `microgram_per_cubic_centimeter` (constant) | `{0.001, 0.0}` | `const Density3DUnit` | Equal to 0.001 kg/m³ |
| `milligram_per_cubic_centimeter` (constant) | `{1.0, 0.0}` | `const Density3DUnit` | Equal to 1 kg/m³ |
| `centigram_per_cubic_centimeter` (constant) | `{10.0, 0.0}` | `const Density3DUnit` | Equal to 10 kg/m³ |
| `decigram_per_cubic_centimeter` (constant) | `{100.0, 0.0}` | `const Density3DUnit` | Equal to 100 kg/m³ |
| `decagram_per_cubic_centimeter` (constant) | `{10000.0, 0.0}` | `const Density3DUnit` | Equal to 10000 kg/m³ |
| `hectogram_per_cubic_centimeter` (constant) | `{100000.0, 0.0}` | `const Density3DUnit` | Equal to 100000 kg/m³ |
| `kilogram_per_cubic_centimeter` (constant) | `{1000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000 kg/m³ |
| `megagram_per_cubic_centimeter` (constant) | `{1000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000 kg/m³ |
| `gigagram_per_cubic_centimeter` (constant) | `{1000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000000 kg/m³ |
| `teragram_per_cubic_centimeter` (constant) | `{1000000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1e15 kg/m³ |
| `petagram_per_cubic_centimeter` (constant) | `{1.0e18, 0.0}` | `const Density3DUnit` | Equal to 1e18 kg/m³ |
| `exagram_per_cubic_centimeter` (constant) | `{1.0e21, 0.0}` | `const Density3DUnit` | Equal to 1e21 kg/m³ |
| `zettagram_per_cubic_centimeter` (constant) | `{1.0e24, 0.0}` | `const Density3DUnit` | Equal to 1e24 kg/m³ |
| `yottagram_per_cubic_centimeter` (constant) | `{1.0e27, 0.0}` | `const Density3DUnit` | Equal to 1e27 kg/m³ |
| `ronnagram_per_cubic_centimeter` (constant) | `{1.0e30, 0.0}` | `const Density3DUnit` | Equal to 1e30 kg/m³ |
| `quettagram_per_cubic_centimeter` (constant) | `{1.0e33, 0.0}` | `const Density3DUnit` | Equal to 1e33 kg/m³ |
| `gram_per_liter` (constant) | `{1.0, 0.0}` | `const Density3DUnit` | Equal to 1 kg/m³ |
| `quectogram_per_liter` (constant) | `{1.0e-30, 0.0}` | `const Density3DUnit` | Equal to 1e-30 kg/m³ |
| `rontogram_per_liter` (constant) | `{1.0e-27, 0.0}` | `const Density3DUnit` | Equal to 1e-27 kg/m³ |
| `yoctogram_per_liter` (constant) | `{1.0e-24, 0.0}` | `const Density3DUnit` | Equal to 1e-24 kg/m³ |
| `zeptogram_per_liter` (constant) | `{1.0e-21, 0.0}` | `const Density3DUnit` | Equal to 1e-21 kg/m³ |
| `attogram_per_liter` (constant) | `{1.0e-18, 0.0}` | `const Density3DUnit` | Equal to 1e-18 kg/m³ |
| `femtogram_per_liter` (constant) | `{1.0e-15, 0.0}` | `const Density3DUnit` | Equal to 1e-15 kg/m³ |
| `picogram_per_liter` (constant) | `{1.0e-12, 0.0}` | `const Density3DUnit` | Equal to 1e-12 kg/m³ |
| `nanogram_per_liter` (constant) | `{1.0e-9, 0.0}` | `const Density3DUnit` | Equal to 1e-09 kg/m³ |
| `microgram_per_liter` (constant) | `{0.000001, 0.0}` | `const Density3DUnit` | Equal to 1e-06 kg/m³ |
| `milligram_per_liter` (constant) | `{0.001, 0.0}` | `const Density3DUnit` | Equal to 0.001 kg/m³ |
| `centigram_per_liter` (constant) | `{0.01, 0.0}` | `const Density3DUnit` | Equal to 0.01 kg/m³ |
| `decigram_per_liter` (constant) | `{0.1, 0.0}` | `const Density3DUnit` | Equal to 0.1 kg/m³ |
| `decagram_per_liter` (constant) | `{10.0, 0.0}` | `const Density3DUnit` | Equal to 10 kg/m³ |
| `hectogram_per_liter` (constant) | `{100.0, 0.0}` | `const Density3DUnit` | Equal to 100 kg/m³ |
| `kilogram_per_liter` (constant) | `{1000.0, 0.0}` | `const Density3DUnit` | Equal to 1000 kg/m³ |
| `megagram_per_liter` (constant) | `{1000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000 kg/m³ |
| `gigagram_per_liter` (constant) | `{1000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000 kg/m³ |
| `teragram_per_liter` (constant) | `{1000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000000 kg/m³ |
| `petagram_per_liter` (constant) | `{1000000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1e15 kg/m³ |
| `exagram_per_liter` (constant) | `{1.0e18, 0.0}` | `const Density3DUnit` | Equal to 1e18 kg/m³ |
| `zettagram_per_liter` (constant) | `{1.0e21, 0.0}` | `const Density3DUnit` | Equal to 1e21 kg/m³ |
| `yottagram_per_liter` (constant) | `{1.0e24, 0.0}` | `const Density3DUnit` | Equal to 1e24 kg/m³ |
| `ronnagram_per_liter` (constant) | `{1.0e27, 0.0}` | `const Density3DUnit` | Equal to 1e27 kg/m³ |
| `quettagram_per_liter` (constant) | `{1.0e30, 0.0}` | `const Density3DUnit` | Equal to 1e30 kg/m³ |
| `gram_per_milliliter` (constant) | `{1000.0, 0.0}` | `const Density3DUnit` | Equal to 1000 kg/m³ |
| `quectogram_per_milliliter` (constant) | `{1.0e-27, 0.0}` | `const Density3DUnit` | Equal to 1e-27 kg/m³ |
| `rontogram_per_milliliter` (constant) | `{1.0e-24, 0.0}` | `const Density3DUnit` | Equal to 1e-24 kg/m³ |
| `yoctogram_per_milliliter` (constant) | `{1.0e-21, 0.0}` | `const Density3DUnit` | Equal to 1e-21 kg/m³ |
| `zeptogram_per_milliliter` (constant) | `{1.0e-18, 0.0}` | `const Density3DUnit` | Equal to 1e-18 kg/m³ |
| `attogram_per_milliliter` (constant) | `{1.0e-15, 0.0}` | `const Density3DUnit` | Equal to 1e-15 kg/m³ |
| `femtogram_per_milliliter` (constant) | `{1.0e-12, 0.0}` | `const Density3DUnit` | Equal to 1e-12 kg/m³ |
| `picogram_per_milliliter` (constant) | `{1.0e-9, 0.0}` | `const Density3DUnit` | Equal to 1e-09 kg/m³ |
| `nanogram_per_milliliter` (constant) | `{0.000001, 0.0}` | `const Density3DUnit` | Equal to 1e-06 kg/m³ |
| `microgram_per_milliliter` (constant) | `{0.001, 0.0}` | `const Density3DUnit` | Equal to 0.001 kg/m³ |
| `milligram_per_milliliter` (constant) | `{1.0, 0.0}` | `const Density3DUnit` | Equal to 1 kg/m³ |
| `centigram_per_milliliter` (constant) | `{10.0, 0.0}` | `const Density3DUnit` | Equal to 10 kg/m³ |
| `decigram_per_milliliter` (constant) | `{100.0, 0.0}` | `const Density3DUnit` | Equal to 100 kg/m³ |
| `decagram_per_milliliter` (constant) | `{10000.0, 0.0}` | `const Density3DUnit` | Equal to 10000 kg/m³ |
| `hectogram_per_milliliter` (constant) | `{100000.0, 0.0}` | `const Density3DUnit` | Equal to 100000 kg/m³ |
| `kilogram_per_milliliter` (constant) | `{1000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000 kg/m³ |
| `megagram_per_milliliter` (constant) | `{1000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000 kg/m³ |
| `gigagram_per_milliliter` (constant) | `{1000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1000000000000 kg/m³ |
| `teragram_per_milliliter` (constant) | `{1000000000000000.0, 0.0}` | `const Density3DUnit` | Equal to 1e15 kg/m³ |
| `petagram_per_milliliter` (constant) | `{1.0e18, 0.0}` | `const Density3DUnit` | Equal to 1e18 kg/m³ |
| `exagram_per_milliliter` (constant) | `{1.0e21, 0.0}` | `const Density3DUnit` | Equal to 1e21 kg/m³ |
| `zettagram_per_milliliter` (constant) | `{1.0e24, 0.0}` | `const Density3DUnit` | Equal to 1e24 kg/m³ |
| `yottagram_per_milliliter` (constant) | `{1.0e27, 0.0}` | `const Density3DUnit` | Equal to 1e27 kg/m³ |
| `ronnagram_per_milliliter` (constant) | `{1.0e30, 0.0}` | `const Density3DUnit` | Equal to 1e30 kg/m³ |
| `quettagram_per_milliliter` (constant) | `{1.0e33, 0.0}` | `const Density3DUnit` | Equal to 1e33 kg/m³ |
| `tonne_per_cubic_meter` (constant) | `{1000.0, 0.0}` | `const Density3DUnit` | Equal to 1000 kg/m³ |
| `pound_per_cubic_yard` (constant) |  | `const Density3DUnit` | Equal to 0.5932764213 kg/m³ |
| `pound_per_cubic_foot` (constant) |  | `const Density3DUnit` | Equal to 16.01846337 kg/m³ |
| `pound_per_cubic_inch` (constant) |  | `const Density3DUnit` | Equal to 27679.90471 kg/m³ |
| `ounce_per_cubic_inch` (constant) |  | `const Density3DUnit` | Equal to 1729.994044 kg/m³ |
| `ounce_per_cubic_foot` (constant) |  | `const Density3DUnit` | Equal to 1.001153961 kg/m³ |
| `ounce_per_cubic_yard` (constant) |  | `const Density3DUnit` | Equal to 0.03707977633 kg/m³ |
| `slug_per_cubic_foot` (constant) |  | `const Density3DUnit` | Equal to 515.3788184 kg/m³ |
| `slug_per_cubic_yard` (constant) |  | `const Density3DUnit` | Equal to 19.08810438 kg/m³ |
| `slug_per_cubic_inch` (constant) |  | `const Density3DUnit` | Equal to 890574.5982 kg/m³ |
| `pound_per_us_gallon` (constant) |  | `const Density3DUnit` | Equal to 119.8264273 kg/m³ |
| `gram_per_square_meter` (constant) | `{0.001, 0.0}` | `const Density2DUnit` | Equal to 0.001 kg/m² |
| `quectogram_per_square_meter` (constant) | `{1.0e-33, 0.0}` | `const Density2DUnit` | Equal to 1e-33 kg/m² |
| `rontogram_per_square_meter` (constant) | `{1.0e-30, 0.0}` | `const Density2DUnit` | Equal to 1e-30 kg/m² |
| `yoctogram_per_square_meter` (constant) | `{1.0e-27, 0.0}` | `const Density2DUnit` | Equal to 1e-27 kg/m² |
| `zeptogram_per_square_meter` (constant) | `{1.0e-24, 0.0}` | `const Density2DUnit` | Equal to 1e-24 kg/m² |
| `attogram_per_square_meter` (constant) | `{1.0e-21, 0.0}` | `const Density2DUnit` | Equal to 1e-21 kg/m² |
| `femtogram_per_square_meter` (constant) | `{1.0e-18, 0.0}` | `const Density2DUnit` | Equal to 1e-18 kg/m² |
| `picogram_per_square_meter` (constant) | `{1.0e-15, 0.0}` | `const Density2DUnit` | Equal to 1e-15 kg/m² |
| `nanogram_per_square_meter` (constant) | `{1.0e-12, 0.0}` | `const Density2DUnit` | Equal to 1e-12 kg/m² |
| `microgram_per_square_meter` (constant) | `{1.0e-9, 0.0}` | `const Density2DUnit` | Equal to 1e-09 kg/m² |
| `milligram_per_square_meter` (constant) | `{0.000001, 0.0}` | `const Density2DUnit` | Equal to 1e-06 kg/m² |
| `centigram_per_square_meter` (constant) | `{0.00001, 0.0}` | `const Density2DUnit` | Equal to 1e-05 kg/m² |
| `decigram_per_square_meter` (constant) | `{0.0001, 0.0}` | `const Density2DUnit` | Equal to 0.0001 kg/m² |
| `decagram_per_square_meter` (constant) | `{0.01, 0.0}` | `const Density2DUnit` | Equal to 0.01 kg/m² |
| `hectogram_per_square_meter` (constant) | `{0.1, 0.0}` | `const Density2DUnit` | Equal to 0.1 kg/m² |
| `kilogram_per_square_meter` (constant) | `{1.0, 0.0}` | `const Density2DUnit` | Equal to 1 kg/m² |
| `megagram_per_square_meter` (constant) | `{1000.0, 0.0}` | `const Density2DUnit` | Equal to 1000 kg/m² |
| `gigagram_per_square_meter` (constant) | `{1000000.0, 0.0}` | `const Density2DUnit` | Equal to 1000000 kg/m² |
| `teragram_per_square_meter` (constant) | `{1000000000.0, 0.0}` | `const Density2DUnit` | Equal to 1000000000 kg/m² |
| `petagram_per_square_meter` (constant) | `{1000000000000.0, 0.0}` | `const Density2DUnit` | Equal to 1000000000000 kg/m² |
| `exagram_per_square_meter` (constant) | `{1000000000000000.0, 0.0}` | `const Density2DUnit` | Equal to 1e15 kg/m² |
| `zettagram_per_square_meter` (constant) | `{1.0e18, 0.0}` | `const Density2DUnit` | Equal to 1e18 kg/m² |
| `yottagram_per_square_meter` (constant) | `{1.0e21, 0.0}` | `const Density2DUnit` | Equal to 1e21 kg/m² |
| `ronnagram_per_square_meter` (constant) | `{1.0e24, 0.0}` | `const Density2DUnit` | Equal to 1e24 kg/m² |
| `quettagram_per_square_meter` (constant) | `{1.0e27, 0.0}` | `const Density2DUnit` | Equal to 1e27 kg/m² |
| `gram_per_square_centimeter` (constant) | `{10.0, 0.0}` | `const Density2DUnit` | Equal to 10 kg/m² |
| `quectogram_per_square_centimeter` (constant) | `{1.0e-29, 0.0}` | `const Density2DUnit` | Equal to 1e-29 kg/m² |
| `rontogram_per_square_centimeter` (constant) | `{1.0e-26, 0.0}` | `const Density2DUnit` | Equal to 1e-26 kg/m² |
| `yoctogram_per_square_centimeter` (constant) | `{1.0e-23, 0.0}` | `const Density2DUnit` | Equal to 1e-23 kg/m² |
| `zeptogram_per_square_centimeter` (constant) | `{1.0e-20, 0.0}` | `const Density2DUnit` | Equal to 1e-20 kg/m² |
| `attogram_per_square_centimeter` (constant) | `{1.0e-17, 0.0}` | `const Density2DUnit` | Equal to 1e-17 kg/m² |
| `femtogram_per_square_centimeter` (constant) | `{1.0e-14, 0.0}` | `const Density2DUnit` | Equal to 1e-14 kg/m² |
| `picogram_per_square_centimeter` (constant) | `{1.0e-11, 0.0}` | `const Density2DUnit` | Equal to 1e-11 kg/m² |
| `nanogram_per_square_centimeter` (constant) | `{1.0e-8, 0.0}` | `const Density2DUnit` | Equal to 1e-08 kg/m² |
| `microgram_per_square_centimeter` (constant) | `{0.00001, 0.0}` | `const Density2DUnit` | Equal to 1e-05 kg/m² |
| `milligram_per_square_centimeter` (constant) | `{0.01, 0.0}` | `const Density2DUnit` | Equal to 0.01 kg/m² |
| `centigram_per_square_centimeter` (constant) | `{0.1, 0.0}` | `const Density2DUnit` | Equal to 0.1 kg/m² |
| `decigram_per_square_centimeter` (constant) | `{1.0, 0.0}` | `const Density2DUnit` | Equal to 1 kg/m² |
| `decagram_per_square_centimeter` (constant) | `{100.0, 0.0}` | `const Density2DUnit` | Equal to 100 kg/m² |
| `hectogram_per_square_centimeter` (constant) | `{1000.0, 0.0}` | `const Density2DUnit` | Equal to 1000 kg/m² |
| `kilogram_per_square_centimeter` (constant) | `{10000.0, 0.0}` | `const Density2DUnit` | Equal to 10000 kg/m² |
| `megagram_per_square_centimeter` (constant) | `{10000000.0, 0.0}` | `const Density2DUnit` | Equal to 10000000 kg/m² |
| `gigagram_per_square_centimeter` (constant) | `{10000000000.0, 0.0}` | `const Density2DUnit` | Equal to 10000000000 kg/m² |
| `teragram_per_square_centimeter` (constant) | `{10000000000000.0, 0.0}` | `const Density2DUnit` | Equal to 10000000000000 kg/m² |
| `petagram_per_square_centimeter` (constant) | `{1.0e16, 0.0}` | `const Density2DUnit` | Equal to 1e16 kg/m² |
| `exagram_per_square_centimeter` (constant) | `{1.0e19, 0.0}` | `const Density2DUnit` | Equal to 1e19 kg/m² |
| `zettagram_per_square_centimeter` (constant) | `{1.0e22, 0.0}` | `const Density2DUnit` | Equal to 1e22 kg/m² |
| `yottagram_per_square_centimeter` (constant) | `{1.0e25, 0.0}` | `const Density2DUnit` | Equal to 1e25 kg/m² |
| `ronnagram_per_square_centimeter` (constant) | `{1.0e28, 0.0}` | `const Density2DUnit` | Equal to 1e28 kg/m² |
| `quettagram_per_square_centimeter` (constant) | `{1.0e31, 0.0}` | `const Density2DUnit` | Equal to 1e31 kg/m² |
| `gram_per_hectare` (constant) | `{1.0e-7, 0.0}` | `const Density2DUnit` | Equal to 1e-07 kg/m² |
| `quectogram_per_hectare` (constant) | `{1.0e-37, 0.0}` | `const Density2DUnit` | Equal to 1e-37 kg/m² |
| `rontogram_per_hectare` (constant) | `{1.0e-34, 0.0}` | `const Density2DUnit` | Equal to 1e-34 kg/m² |
| `yoctogram_per_hectare` (constant) | `{1.0e-31, 0.0}` | `const Density2DUnit` | Equal to 1e-31 kg/m² |
| `zeptogram_per_hectare` (constant) | `{1.0e-28, 0.0}` | `const Density2DUnit` | Equal to 1e-28 kg/m² |
| `attogram_per_hectare` (constant) | `{1.0e-25, 0.0}` | `const Density2DUnit` | Equal to 1e-25 kg/m² |
| `femtogram_per_hectare` (constant) | `{1.0e-22, 0.0}` | `const Density2DUnit` | Equal to 1e-22 kg/m² |
| `picogram_per_hectare` (constant) | `{1.0e-19, 0.0}` | `const Density2DUnit` | Equal to 1e-19 kg/m² |
| `nanogram_per_hectare` (constant) | `{1.0e-16, 0.0}` | `const Density2DUnit` | Equal to 1e-16 kg/m² |
| `microgram_per_hectare` (constant) | `{1.0e-13, 0.0}` | `const Density2DUnit` | Equal to 1e-13 kg/m² |
| `milligram_per_hectare` (constant) | `{1.0e-10, 0.0}` | `const Density2DUnit` | Equal to 1e-10 kg/m² |
| `centigram_per_hectare` (constant) | `{1.0e-9, 0.0}` | `const Density2DUnit` | Equal to 1e-09 kg/m² |
| `decigram_per_hectare` (constant) | `{1.0e-8, 0.0}` | `const Density2DUnit` | Equal to 1e-08 kg/m² |
| `decagram_per_hectare` (constant) | `{0.000001, 0.0}` | `const Density2DUnit` | Equal to 1e-06 kg/m² |
| `hectogram_per_hectare` (constant) | `{0.00001, 0.0}` | `const Density2DUnit` | Equal to 1e-05 kg/m² |
| `kilogram_per_hectare` (constant) | `{0.0001, 0.0}` | `const Density2DUnit` | Equal to 0.0001 kg/m² |
| `megagram_per_hectare` (constant) | `{0.1, 0.0}` | `const Density2DUnit` | Equal to 0.1 kg/m² |
| `gigagram_per_hectare` (constant) | `{100.0, 0.0}` | `const Density2DUnit` | Equal to 100 kg/m² |
| `teragram_per_hectare` (constant) | `{100000.0, 0.0}` | `const Density2DUnit` | Equal to 100000 kg/m² |
| `petagram_per_hectare` (constant) | `{100000000.0, 0.0}` | `const Density2DUnit` | Equal to 100000000 kg/m² |
| `exagram_per_hectare` (constant) | `{100000000000.0, 0.0}` | `const Density2DUnit` | Equal to 100000000000 kg/m² |
| `zettagram_per_hectare` (constant) | `{100000000000000.0, 0.0}` | `const Density2DUnit` | Equal to 100000000000000 kg/m² |
| `yottagram_per_hectare` (constant) | `{1.0e17, 0.0}` | `const Density2DUnit` | Equal to 1e17 kg/m² |
| `ronnagram_per_hectare` (constant) | `{1.0e20, 0.0}` | `const Density2DUnit` | Equal to 1e20 kg/m² |
| `quettagram_per_hectare` (constant) | `{1.0e23, 0.0}` | `const Density2DUnit` | Equal to 1e23 kg/m² |
| `tonne_per_hectare` (constant) | `{0.1, 0.0}` | `const Density2DUnit` | Equal to 0.1 kg/m² |
| `pound_per_square_inch` (constant) |  | `const Density2DUnit` | Equal to 703.0695796 kg/m² |
| `pound_per_square_foot` (constant) |  | `const Density2DUnit` | Equal to 4.882427636 kg/m² |
| `pound_per_square_yard` (constant) |  | `const Density2DUnit` | Equal to 0.5424919596 kg/m² |
| `ounce_per_square_inch` (constant) |  | `const Density2DUnit` | Equal to 43.94184873 kg/m² |
| `ounce_per_square_foot` (constant) |  | `const Density2DUnit` | Equal to 0.3051517273 kg/m² |
| `ounce_per_square_yard` (constant) |  | `const Density2DUnit` | Equal to 0.03390574747 kg/m² |

### `std::units::mass_flow`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `gram_per_second` (constant) | `{0.001, 0.0}` | `const MassFlowRateUnit` | Equal to 0.001 kg/s |
| `quectogram_per_second` (constant) | `{1.0e-33, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-33 kg/s |
| `rontogram_per_second` (constant) | `{1.0e-30, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-30 kg/s |
| `yoctogram_per_second` (constant) | `{1.0e-27, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-27 kg/s |
| `zeptogram_per_second` (constant) | `{1.0e-24, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-24 kg/s |
| `attogram_per_second` (constant) | `{1.0e-21, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-21 kg/s |
| `femtogram_per_second` (constant) | `{1.0e-18, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-18 kg/s |
| `picogram_per_second` (constant) | `{1.0e-15, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-15 kg/s |
| `nanogram_per_second` (constant) | `{1.0e-12, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-12 kg/s |
| `microgram_per_second` (constant) | `{1.0e-9, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-09 kg/s |
| `milligram_per_second` (constant) | `{0.000001, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-06 kg/s |
| `centigram_per_second` (constant) | `{0.00001, 0.0}` | `const MassFlowRateUnit` | Equal to 1e-05 kg/s |
| `decigram_per_second` (constant) | `{0.0001, 0.0}` | `const MassFlowRateUnit` | Equal to 0.0001 kg/s |
| `decagram_per_second` (constant) | `{0.01, 0.0}` | `const MassFlowRateUnit` | Equal to 0.01 kg/s |
| `hectogram_per_second` (constant) | `{0.1, 0.0}` | `const MassFlowRateUnit` | Equal to 0.1 kg/s |
| `kilogram_per_second` (constant) | `{1.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1 kg/s |
| `megagram_per_second` (constant) | `{1000.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1000 kg/s |
| `gigagram_per_second` (constant) | `{1000000.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1000000 kg/s |
| `teragram_per_second` (constant) | `{1000000000.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1000000000 kg/s |
| `petagram_per_second` (constant) | `{1000000000000.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1000000000000 kg/s |
| `exagram_per_second` (constant) | `{1000000000000000.0, 0.0}` | `const MassFlowRateUnit` | Equal to 1e15 kg/s |
| `zettagram_per_second` (constant) | `{1.0e18, 0.0}` | `const MassFlowRateUnit` | Equal to 1e18 kg/s |
| `yottagram_per_second` (constant) | `{1.0e21, 0.0}` | `const MassFlowRateUnit` | Equal to 1e21 kg/s |
| `ronnagram_per_second` (constant) | `{1.0e24, 0.0}` | `const MassFlowRateUnit` | Equal to 1e24 kg/s |
| `quettagram_per_second` (constant) | `{1.0e27, 0.0}` | `const MassFlowRateUnit` | Equal to 1e27 kg/s |
| `gram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-05 kg/s |
| `quectogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-35 kg/s |
| `rontogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-32 kg/s |
| `yoctogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-29 kg/s |
| `zeptogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-26 kg/s |
| `attogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-23 kg/s |
| `femtogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-20 kg/s |
| `picogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-17 kg/s |
| `nanogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-14 kg/s |
| `microgram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-11 kg/s |
| `milligram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-08 kg/s |
| `centigram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-07 kg/s |
| `decigram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e-06 kg/s |
| `decagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 0.0001666666667 kg/s |
| `hectogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 0.001666666667 kg/s |
| `kilogram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 0.01666666667 kg/s |
| `megagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 16.66666667 kg/s |
| `gigagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 16666.66667 kg/s |
| `teragram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 16666666.67 kg/s |
| `petagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e10 kg/s |
| `exagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e13 kg/s |
| `zettagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e16 kg/s |
| `yottagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e19 kg/s |
| `ronnagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e22 kg/s |
| `quettagram_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 1.666666667e25 kg/s |
| `gram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-07 kg/s |
| `quectogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-37 kg/s |
| `rontogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-34 kg/s |
| `yoctogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-31 kg/s |
| `zeptogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-28 kg/s |
| `attogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-25 kg/s |
| `femtogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-22 kg/s |
| `picogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-19 kg/s |
| `nanogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-16 kg/s |
| `microgram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-13 kg/s |
| `milligram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-10 kg/s |
| `centigram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-09 kg/s |
| `decigram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-08 kg/s |
| `decagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-06 kg/s |
| `hectogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e-05 kg/s |
| `kilogram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 0.0002777777778 kg/s |
| `megagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 0.2777777778 kg/s |
| `gigagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 277.7777778 kg/s |
| `teragram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 277777.7778 kg/s |
| `petagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 277777777.8 kg/s |
| `exagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e11 kg/s |
| `zettagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e14 kg/s |
| `yottagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e17 kg/s |
| `ronnagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e20 kg/s |
| `quettagram_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 2.777777778e23 kg/s |
| `pound_per_second` (constant) | `{0.45359237, 0.0}` | `const MassFlowRateUnit` | Equal to 0.45359237 kg/s |
| `pound_per_minute` (constant) |  | `const MassFlowRateUnit` | Equal to 0.007559872833 kg/s |
| `pound_per_hour` (constant) |  | `const MassFlowRateUnit` | Equal to 0.0001259978806 kg/s |

### `std::units::volume_flow`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `cubic_meter_per_second` (constant) | `{1.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1 m³/s |
| `cubic_meter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.01666666667 m³/s |
| `cubic_meter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.0002777777778 m³/s |
| `liter_per_second` (constant) | `{0.001, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.001 m³/s |
| `quectoliter_per_second` (constant) | `{1.0e-33, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-33 m³/s |
| `rontoliter_per_second` (constant) | `{1.0e-30, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-30 m³/s |
| `yoctoliter_per_second` (constant) | `{1.0e-27, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-27 m³/s |
| `zeptoliter_per_second` (constant) | `{1.0e-24, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-24 m³/s |
| `attoliter_per_second` (constant) | `{1.0e-21, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-21 m³/s |
| `femtoliter_per_second` (constant) | `{1.0e-18, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-18 m³/s |
| `picoliter_per_second` (constant) | `{1.0e-15, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-15 m³/s |
| `nanoliter_per_second` (constant) | `{1.0e-12, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-12 m³/s |
| `microliter_per_second` (constant) | `{1.0e-9, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-09 m³/s |
| `milliliter_per_second` (constant) | `{0.000001, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-06 m³/s |
| `centiliter_per_second` (constant) | `{0.00001, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e-05 m³/s |
| `deciliter_per_second` (constant) | `{0.0001, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.0001 m³/s |
| `decaliter_per_second` (constant) | `{0.01, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.01 m³/s |
| `hectoliter_per_second` (constant) | `{0.1, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.1 m³/s |
| `kiloliter_per_second` (constant) | `{1.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1 m³/s |
| `megaliter_per_second` (constant) | `{1000.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1000 m³/s |
| `gigaliter_per_second` (constant) | `{1000000.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1000000 m³/s |
| `teraliter_per_second` (constant) | `{1000000000.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1000000000 m³/s |
| `petaliter_per_second` (constant) | `{1000000000000.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1000000000000 m³/s |
| `exaliter_per_second` (constant) | `{1000000000000000.0, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e15 m³/s |
| `zettaliter_per_second` (constant) | `{1.0e18, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e18 m³/s |
| `yottaliter_per_second` (constant) | `{1.0e21, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e21 m³/s |
| `ronnaliter_per_second` (constant) | `{1.0e24, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e24 m³/s |
| `quettaliter_per_second` (constant) | `{1.0e27, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1e27 m³/s |
| `liter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-05 m³/s |
| `quectoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-35 m³/s |
| `rontoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-32 m³/s |
| `yoctoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-29 m³/s |
| `zeptoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-26 m³/s |
| `attoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-23 m³/s |
| `femtoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-20 m³/s |
| `picoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-17 m³/s |
| `nanoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-14 m³/s |
| `microliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-11 m³/s |
| `milliliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-08 m³/s |
| `centiliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-07 m³/s |
| `deciliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e-06 m³/s |
| `decaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.0001666666667 m³/s |
| `hectoliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.001666666667 m³/s |
| `kiloliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.01666666667 m³/s |
| `megaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 16.66666667 m³/s |
| `gigaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 16666.66667 m³/s |
| `teraliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 16666666.67 m³/s |
| `petaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e10 m³/s |
| `exaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e13 m³/s |
| `zettaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e16 m³/s |
| `yottaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e19 m³/s |
| `ronnaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e22 m³/s |
| `quettaliter_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.666666667e25 m³/s |
| `liter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-07 m³/s |
| `quectoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-37 m³/s |
| `rontoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-34 m³/s |
| `yoctoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-31 m³/s |
| `zeptoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-28 m³/s |
| `attoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-25 m³/s |
| `femtoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-22 m³/s |
| `picoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-19 m³/s |
| `nanoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-16 m³/s |
| `microliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-13 m³/s |
| `milliliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-10 m³/s |
| `centiliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-09 m³/s |
| `deciliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-08 m³/s |
| `decaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-06 m³/s |
| `hectoliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e-05 m³/s |
| `kiloliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.0002777777778 m³/s |
| `megaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 0.2777777778 m³/s |
| `gigaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 277.7777778 m³/s |
| `teraliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 277777.7778 m³/s |
| `petaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 277777777.8 m³/s |
| `exaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e11 m³/s |
| `zettaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e14 m³/s |
| `yottaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e17 m³/s |
| `ronnaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e20 m³/s |
| `quettaliter_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.777777778e23 m³/s |
| `us_gallon_per_second` (constant) | `{0.003785411784, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.003785411784 m³/s |
| `us_gallon_per_minute` (constant) | `{0.0000630901964, 0.0}` | `const VolumeFlowRateUnit` | Equal to 6.30901964e-05 m³/s |
| `us_gallon_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 1.051503273e-06 m³/s |
| `cubic_foot_per_second` (constant) | `{0.028316846592, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.02831684659 m³/s |
| `cubic_foot_per_minute` (constant) | `{0.0004719474432, 0.0}` | `const VolumeFlowRateUnit` | Equal to 0.0004719474432 m³/s |
| `cubic_foot_per_hour` (constant) | `{0.00000786579072, 0.0}` | `const VolumeFlowRateUnit` | Equal to 7.86579072e-06 m³/s |
| `cubic_inch_per_second` (constant) | `{0.000016387064, 0.0}` | `const VolumeFlowRateUnit` | Equal to 1.6387064e-05 m³/s |
| `cubic_inch_per_minute` (constant) |  | `const VolumeFlowRateUnit` | Equal to 2.731177333e-07 m³/s |
| `cubic_inch_per_hour` (constant) |  | `const VolumeFlowRateUnit` | Equal to 4.551962222e-09 m³/s |

### `std::units::area_flow`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `square_meter_per_second` (constant) | `{1.0, 0.0}` | `const AreaFlowRateUnit` | Equal to 1 m²/s |
| `square_meter_per_minute` (constant) |  | `const AreaFlowRateUnit` | Equal to 0.01666666667 m²/s |
| `square_meter_per_hour` (constant) |  | `const AreaFlowRateUnit` | Equal to 0.0002777777778 m²/s |
| `square_foot_per_second` (constant) | `{0.09290304, 0.0}` | `const AreaFlowRateUnit` | Equal to 0.09290304 m²/s |
| `square_foot_per_minute` (constant) | `{0.001548384, 0.0}` | `const AreaFlowRateUnit` | Equal to 0.001548384 m²/s |
| `square_foot_per_hour` (constant) | `{0.0000258064, 0.0}` | `const AreaFlowRateUnit` | Equal to 2.58064e-05 m²/s |
| `square_inch_per_second` (constant) | `{0.00064516, 0.0}` | `const AreaFlowRateUnit` | Equal to 0.00064516 m²/s |
| `square_inch_per_minute` (constant) |  | `const AreaFlowRateUnit` | Equal to 1.075266667e-05 m²/s |
| `square_inch_per_hour` (constant) |  | `const AreaFlowRateUnit` | Equal to 1.792111111e-07 m²/s |

### `std::units::molar_flow`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `mole_per_second` (constant) | `{1.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1 mol/s |
| `quectomole_per_second` (constant) | `{1.0e-30, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-30 mol/s |
| `rontomole_per_second` (constant) | `{1.0e-27, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-27 mol/s |
| `yoctomole_per_second` (constant) | `{1.0e-24, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-24 mol/s |
| `zeptomole_per_second` (constant) | `{1.0e-21, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-21 mol/s |
| `attomole_per_second` (constant) | `{1.0e-18, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-18 mol/s |
| `femtomole_per_second` (constant) | `{1.0e-15, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-15 mol/s |
| `picomole_per_second` (constant) | `{1.0e-12, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-12 mol/s |
| `nanomole_per_second` (constant) | `{1.0e-9, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-09 mol/s |
| `micromole_per_second` (constant) | `{0.000001, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e-06 mol/s |
| `millimole_per_second` (constant) | `{0.001, 0.0}` | `const MolarFlowRateUnit` | Equal to 0.001 mol/s |
| `centimole_per_second` (constant) | `{0.01, 0.0}` | `const MolarFlowRateUnit` | Equal to 0.01 mol/s |
| `decimole_per_second` (constant) | `{0.1, 0.0}` | `const MolarFlowRateUnit` | Equal to 0.1 mol/s |
| `decamole_per_second` (constant) | `{10.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 10 mol/s |
| `hectomole_per_second` (constant) | `{100.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 100 mol/s |
| `kilomole_per_second` (constant) | `{1000.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1000 mol/s |
| `megamole_per_second` (constant) | `{1000000.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1000000 mol/s |
| `gigamole_per_second` (constant) | `{1000000000.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1000000000 mol/s |
| `teramole_per_second` (constant) | `{1000000000000.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1000000000000 mol/s |
| `petamole_per_second` (constant) | `{1000000000000000.0, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e15 mol/s |
| `examole_per_second` (constant) | `{1.0e18, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e18 mol/s |
| `zettamole_per_second` (constant) | `{1.0e21, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e21 mol/s |
| `yottamole_per_second` (constant) | `{1.0e24, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e24 mol/s |
| `ronnamole_per_second` (constant) | `{1.0e27, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e27 mol/s |
| `quettamole_per_second` (constant) | `{1.0e30, 0.0}` | `const MolarFlowRateUnit` | Equal to 1e30 mol/s |
| `mole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.01666666667 mol/s |
| `quectomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-32 mol/s |
| `rontomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-29 mol/s |
| `yoctomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-26 mol/s |
| `zeptomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-23 mol/s |
| `attomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-20 mol/s |
| `femtomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-17 mol/s |
| `picomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-14 mol/s |
| `nanomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-11 mol/s |
| `micromole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-08 mol/s |
| `millimole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e-05 mol/s |
| `centimole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.0001666666667 mol/s |
| `decimole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.001666666667 mol/s |
| `decamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.1666666667 mol/s |
| `hectomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667 mol/s |
| `kilomole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 16.66666667 mol/s |
| `megamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 16666.66667 mol/s |
| `gigamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 16666666.67 mol/s |
| `teramole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e10 mol/s |
| `petamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e13 mol/s |
| `examole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e16 mol/s |
| `zettamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e19 mol/s |
| `yottamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e22 mol/s |
| `ronnamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e25 mol/s |
| `quettamole_per_minute` (constant) |  | `const MolarFlowRateUnit` | Equal to 1.666666667e28 mol/s |
| `mole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.0002777777778 mol/s |
| `quectomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-34 mol/s |
| `rontomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-31 mol/s |
| `yoctomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-28 mol/s |
| `zeptomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-25 mol/s |
| `attomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-22 mol/s |
| `femtomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-19 mol/s |
| `picomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-16 mol/s |
| `nanomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-13 mol/s |
| `micromole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-10 mol/s |
| `millimole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-07 mol/s |
| `centimole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-06 mol/s |
| `decimole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e-05 mol/s |
| `decamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.002777777778 mol/s |
| `hectomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.02777777778 mol/s |
| `kilomole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 0.2777777778 mol/s |
| `megamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 277.7777778 mol/s |
| `gigamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 277777.7778 mol/s |
| `teramole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 277777777.8 mol/s |
| `petamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e11 mol/s |
| `examole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e14 mol/s |
| `zettamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e17 mol/s |
| `yottamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e20 mol/s |
| `ronnamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e23 mol/s |
| `quettamole_per_hour` (constant) |  | `const MolarFlowRateUnit` | Equal to 2.777777778e26 mol/s |

### `std::units::concentration`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `mole_per_cubic_meter` (constant) | `{1.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1 mol/m³ |
| `quectomole_per_cubic_meter` (constant) | `{1.0e-30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-30 mol/m³ |
| `rontomole_per_cubic_meter` (constant) | `{1.0e-27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-27 mol/m³ |
| `yoctomole_per_cubic_meter` (constant) | `{1.0e-24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-24 mol/m³ |
| `zeptomole_per_cubic_meter` (constant) | `{1.0e-21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-21 mol/m³ |
| `attomole_per_cubic_meter` (constant) | `{1.0e-18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-18 mol/m³ |
| `femtomole_per_cubic_meter` (constant) | `{1.0e-15, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-15 mol/m³ |
| `picomole_per_cubic_meter` (constant) | `{1.0e-12, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-12 mol/m³ |
| `nanomole_per_cubic_meter` (constant) | `{1.0e-9, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-09 mol/m³ |
| `micromole_per_cubic_meter` (constant) | `{0.000001, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-06 mol/m³ |
| `millimole_per_cubic_meter` (constant) | `{0.001, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.001 mol/m³ |
| `centimole_per_cubic_meter` (constant) | `{0.01, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.01 mol/m³ |
| `decimole_per_cubic_meter` (constant) | `{0.1, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.1 mol/m³ |
| `decamole_per_cubic_meter` (constant) | `{10.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10 mol/m³ |
| `hectomole_per_cubic_meter` (constant) | `{100.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100 mol/m³ |
| `kilomole_per_cubic_meter` (constant) | `{1000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000 mol/m³ |
| `megamole_per_cubic_meter` (constant) | `{1000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000 mol/m³ |
| `gigamole_per_cubic_meter` (constant) | `{1000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000 mol/m³ |
| `teramole_per_cubic_meter` (constant) | `{1000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000000 mol/m³ |
| `petamole_per_cubic_meter` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e15 mol/m³ |
| `examole_per_cubic_meter` (constant) | `{1.0e18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e18 mol/m³ |
| `zettamole_per_cubic_meter` (constant) | `{1.0e21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e21 mol/m³ |
| `yottamole_per_cubic_meter` (constant) | `{1.0e24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e24 mol/m³ |
| `ronnamole_per_cubic_meter` (constant) | `{1.0e27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e27 mol/m³ |
| `quettamole_per_cubic_meter` (constant) | `{1.0e30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e30 mol/m³ |
| `mole_per_cubic_centimeter` (constant) | `{1000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000 mol/m³ |
| `quectomole_per_cubic_centimeter` (constant) | `{1.0e-24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-24 mol/m³ |
| `rontomole_per_cubic_centimeter` (constant) | `{1.0e-21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-21 mol/m³ |
| `yoctomole_per_cubic_centimeter` (constant) | `{1.0e-18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-18 mol/m³ |
| `zeptomole_per_cubic_centimeter` (constant) | `{1.0e-15, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-15 mol/m³ |
| `attomole_per_cubic_centimeter` (constant) | `{1.0e-12, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-12 mol/m³ |
| `femtomole_per_cubic_centimeter` (constant) | `{1.0e-9, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-09 mol/m³ |
| `picomole_per_cubic_centimeter` (constant) | `{0.000001, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-06 mol/m³ |
| `nanomole_per_cubic_centimeter` (constant) | `{0.001, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.001 mol/m³ |
| `micromole_per_cubic_centimeter` (constant) | `{1.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1 mol/m³ |
| `millimole_per_cubic_centimeter` (constant) | `{1000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000 mol/m³ |
| `centimole_per_cubic_centimeter` (constant) | `{10000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000 mol/m³ |
| `decimole_per_cubic_centimeter` (constant) | `{100000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000 mol/m³ |
| `decamole_per_cubic_centimeter` (constant) | `{10000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000000 mol/m³ |
| `hectomole_per_cubic_centimeter` (constant) | `{100000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000000 mol/m³ |
| `kilomole_per_cubic_centimeter` (constant) | `{1000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000 mol/m³ |
| `megamole_per_cubic_centimeter` (constant) | `{1000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000000 mol/m³ |
| `gigamole_per_cubic_centimeter` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e15 mol/m³ |
| `teramole_per_cubic_centimeter` (constant) | `{1.0e18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e18 mol/m³ |
| `petamole_per_cubic_centimeter` (constant) | `{1.0e21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e21 mol/m³ |
| `examole_per_cubic_centimeter` (constant) | `{1.0e24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e24 mol/m³ |
| `zettamole_per_cubic_centimeter` (constant) | `{1.0e27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e27 mol/m³ |
| `yottamole_per_cubic_centimeter` (constant) | `{1.0e30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e30 mol/m³ |
| `ronnamole_per_cubic_centimeter` (constant) | `{1.0e33, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e33 mol/m³ |
| `quettamole_per_cubic_centimeter` (constant) | `{1.0e36, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e36 mol/m³ |
| `mole_per_cubic_millimeter` (constant) | `{1000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000 mol/m³ |
| `quectomole_per_cubic_millimeter` (constant) | `{1.0e-21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-21 mol/m³ |
| `rontomole_per_cubic_millimeter` (constant) | `{1.0e-18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-18 mol/m³ |
| `yoctomole_per_cubic_millimeter` (constant) | `{1.0e-15, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-15 mol/m³ |
| `zeptomole_per_cubic_millimeter` (constant) | `{1.0e-12, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-12 mol/m³ |
| `attomole_per_cubic_millimeter` (constant) | `{1.0e-9, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-09 mol/m³ |
| `femtomole_per_cubic_millimeter` (constant) | `{0.000001, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-06 mol/m³ |
| `picomole_per_cubic_millimeter` (constant) | `{0.001, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.001 mol/m³ |
| `nanomole_per_cubic_millimeter` (constant) | `{1.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1 mol/m³ |
| `micromole_per_cubic_millimeter` (constant) | `{1000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000 mol/m³ |
| `millimole_per_cubic_millimeter` (constant) | `{1000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000 mol/m³ |
| `centimole_per_cubic_millimeter` (constant) | `{10000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000000 mol/m³ |
| `decimole_per_cubic_millimeter` (constant) | `{100000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000000 mol/m³ |
| `decamole_per_cubic_millimeter` (constant) | `{10000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000000000 mol/m³ |
| `hectomole_per_cubic_millimeter` (constant) | `{100000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000000000 mol/m³ |
| `kilomole_per_cubic_millimeter` (constant) | `{1000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000000 mol/m³ |
| `megamole_per_cubic_millimeter` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e15 mol/m³ |
| `gigamole_per_cubic_millimeter` (constant) | `{1.0e18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e18 mol/m³ |
| `teramole_per_cubic_millimeter` (constant) | `{1.0e21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e21 mol/m³ |
| `petamole_per_cubic_millimeter` (constant) | `{1.0e24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e24 mol/m³ |
| `examole_per_cubic_millimeter` (constant) | `{1.0e27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e27 mol/m³ |
| `zettamole_per_cubic_millimeter` (constant) | `{1.0e30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e30 mol/m³ |
| `yottamole_per_cubic_millimeter` (constant) | `{1.0e33, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e33 mol/m³ |
| `ronnamole_per_cubic_millimeter` (constant) | `{1.0e36, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e36 mol/m³ |
| `quettamole_per_cubic_millimeter` (constant) | `{1.0e39, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e39 mol/m³ |
| `molar` (constant) | `{1000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000 mol/m³ |
| `quectomolar` (constant) | `{1.0e-27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-27 mol/m³ |
| `rontomolar` (constant) | `{1.0e-24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-24 mol/m³ |
| `yoctomolar` (constant) | `{1.0e-21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-21 mol/m³ |
| `zeptomolar` (constant) | `{1.0e-18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-18 mol/m³ |
| `attomolar` (constant) | `{1.0e-15, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-15 mol/m³ |
| `femtomolar` (constant) | `{1.0e-12, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-12 mol/m³ |
| `picomolar` (constant) | `{1.0e-9, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-09 mol/m³ |
| `nanomolar` (constant) | `{0.000001, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-06 mol/m³ |
| `micromolar` (constant) | `{0.001, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.001 mol/m³ |
| `millimolar` (constant) | `{1.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1 mol/m³ |
| `centimolar` (constant) | `{10.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10 mol/m³ |
| `decimolar` (constant) | `{100.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100 mol/m³ |
| `decamolar` (constant) | `{10000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000 mol/m³ |
| `hectomolar` (constant) | `{100000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000 mol/m³ |
| `kilomolar` (constant) | `{1000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000 mol/m³ |
| `megamolar` (constant) | `{1000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000 mol/m³ |
| `gigamolar` (constant) | `{1000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000000 mol/m³ |
| `teramolar` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e15 mol/m³ |
| `petamolar` (constant) | `{1.0e18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e18 mol/m³ |
| `examolar` (constant) | `{1.0e21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e21 mol/m³ |
| `zettamolar` (constant) | `{1.0e24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e24 mol/m³ |
| `yottamolar` (constant) | `{1.0e27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e27 mol/m³ |
| `ronnamolar` (constant) | `{1.0e30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e30 mol/m³ |
| `quettamolar` (constant) | `{1.0e33, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e33 mol/m³ |
| `mole_per_milliliter` (constant) | `{1000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000 mol/m³ |
| `quectomole_per_milliliter` (constant) | `{1.0e-24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-24 mol/m³ |
| `rontomole_per_milliliter` (constant) | `{1.0e-21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-21 mol/m³ |
| `yoctomole_per_milliliter` (constant) | `{1.0e-18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-18 mol/m³ |
| `zeptomole_per_milliliter` (constant) | `{1.0e-15, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-15 mol/m³ |
| `attomole_per_milliliter` (constant) | `{1.0e-12, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-12 mol/m³ |
| `femtomole_per_milliliter` (constant) | `{1.0e-9, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-09 mol/m³ |
| `picomole_per_milliliter` (constant) | `{0.000001, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e-06 mol/m³ |
| `nanomole_per_milliliter` (constant) | `{0.001, 0.0}` | `const MolarityVolumeUnit` | Equal to 0.001 mol/m³ |
| `micromole_per_milliliter` (constant) | `{1.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1 mol/m³ |
| `millimole_per_milliliter` (constant) | `{1000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000 mol/m³ |
| `centimole_per_milliliter` (constant) | `{10000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000 mol/m³ |
| `decimole_per_milliliter` (constant) | `{100000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000 mol/m³ |
| `decamole_per_milliliter` (constant) | `{10000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 10000000 mol/m³ |
| `hectomole_per_milliliter` (constant) | `{100000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 100000000 mol/m³ |
| `kilomole_per_milliliter` (constant) | `{1000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000 mol/m³ |
| `megamole_per_milliliter` (constant) | `{1000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1000000000000 mol/m³ |
| `gigamole_per_milliliter` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e15 mol/m³ |
| `teramole_per_milliliter` (constant) | `{1.0e18, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e18 mol/m³ |
| `petamole_per_milliliter` (constant) | `{1.0e21, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e21 mol/m³ |
| `examole_per_milliliter` (constant) | `{1.0e24, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e24 mol/m³ |
| `zettamole_per_milliliter` (constant) | `{1.0e27, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e27 mol/m³ |
| `yottamole_per_milliliter` (constant) | `{1.0e30, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e30 mol/m³ |
| `ronnamole_per_milliliter` (constant) | `{1.0e33, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e33 mol/m³ |
| `quettamole_per_milliliter` (constant) | `{1.0e36, 0.0}` | `const MolarityVolumeUnit` | Equal to 1e36 mol/m³ |

### `std::units::dosage`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `liter_per_kilogram` (constant) | `{0.001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.001 m³/kg |
| `quectoliter_per_kilogram` (constant) | `{1.0e-33, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-33 m³/kg |
| `rontoliter_per_kilogram` (constant) | `{1.0e-30, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-30 m³/kg |
| `yoctoliter_per_kilogram` (constant) | `{1.0e-27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-27 m³/kg |
| `zeptoliter_per_kilogram` (constant) | `{1.0e-24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-24 m³/kg |
| `attoliter_per_kilogram` (constant) | `{1.0e-21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-21 m³/kg |
| `femtoliter_per_kilogram` (constant) | `{1.0e-18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-18 m³/kg |
| `picoliter_per_kilogram` (constant) | `{1.0e-15, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-15 m³/kg |
| `nanoliter_per_kilogram` (constant) | `{1.0e-12, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-12 m³/kg |
| `microliter_per_kilogram` (constant) | `{1.0e-9, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-09 m³/kg |
| `milliliter_per_kilogram` (constant) | `{0.000001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-06 m³/kg |
| `centiliter_per_kilogram` (constant) | `{0.00001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-05 m³/kg |
| `deciliter_per_kilogram` (constant) | `{0.0001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.0001 m³/kg |
| `decaliter_per_kilogram` (constant) | `{0.01, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.01 m³/kg |
| `hectoliter_per_kilogram` (constant) | `{0.1, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.1 m³/kg |
| `kiloliter_per_kilogram` (constant) | `{1.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1 m³/kg |
| `megaliter_per_kilogram` (constant) | `{1000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000 m³/kg |
| `gigaliter_per_kilogram` (constant) | `{1000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000 m³/kg |
| `teraliter_per_kilogram` (constant) | `{1000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000 m³/kg |
| `petaliter_per_kilogram` (constant) | `{1000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000000 m³/kg |
| `exaliter_per_kilogram` (constant) | `{1000000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e15 m³/kg |
| `zettaliter_per_kilogram` (constant) | `{1.0e18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e18 m³/kg |
| `yottaliter_per_kilogram` (constant) | `{1.0e21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e21 m³/kg |
| `ronnaliter_per_kilogram` (constant) | `{1.0e24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e24 m³/kg |
| `quettaliter_per_kilogram` (constant) | `{1.0e27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e27 m³/kg |
| `liter_per_gram` (constant) | `{1.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1 m³/kg |
| `quectoliter_per_gram` (constant) | `{1.0e-30, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-30 m³/kg |
| `rontoliter_per_gram` (constant) | `{1.0e-27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-27 m³/kg |
| `yoctoliter_per_gram` (constant) | `{1.0e-24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-24 m³/kg |
| `zeptoliter_per_gram` (constant) | `{1.0e-21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-21 m³/kg |
| `attoliter_per_gram` (constant) | `{1.0e-18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-18 m³/kg |
| `femtoliter_per_gram` (constant) | `{1.0e-15, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-15 m³/kg |
| `picoliter_per_gram` (constant) | `{1.0e-12, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-12 m³/kg |
| `nanoliter_per_gram` (constant) | `{1.0e-9, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-09 m³/kg |
| `microliter_per_gram` (constant) | `{0.000001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-06 m³/kg |
| `milliliter_per_gram` (constant) | `{0.001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.001 m³/kg |
| `centiliter_per_gram` (constant) | `{0.01, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.01 m³/kg |
| `deciliter_per_gram` (constant) | `{0.1, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.1 m³/kg |
| `decaliter_per_gram` (constant) | `{10.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 10 m³/kg |
| `hectoliter_per_gram` (constant) | `{100.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 100 m³/kg |
| `kiloliter_per_gram` (constant) | `{1000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000 m³/kg |
| `megaliter_per_gram` (constant) | `{1000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000 m³/kg |
| `gigaliter_per_gram` (constant) | `{1000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000 m³/kg |
| `teraliter_per_gram` (constant) | `{1000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000000 m³/kg |
| `petaliter_per_gram` (constant) | `{1000000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e15 m³/kg |
| `exaliter_per_gram` (constant) | `{1.0e18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e18 m³/kg |
| `zettaliter_per_gram` (constant) | `{1.0e21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e21 m³/kg |
| `yottaliter_per_gram` (constant) | `{1.0e24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e24 m³/kg |
| `ronnaliter_per_gram` (constant) | `{1.0e27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e27 m³/kg |
| `quettaliter_per_gram` (constant) | `{1.0e30, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e30 m³/kg |
| `liter_per_milligram` (constant) | `{1000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000 m³/kg |
| `quectoliter_per_milligram` (constant) | `{1.0e-27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-27 m³/kg |
| `rontoliter_per_milligram` (constant) | `{1.0e-24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-24 m³/kg |
| `yoctoliter_per_milligram` (constant) | `{1.0e-21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-21 m³/kg |
| `zeptoliter_per_milligram` (constant) | `{1.0e-18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-18 m³/kg |
| `attoliter_per_milligram` (constant) | `{1.0e-15, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-15 m³/kg |
| `femtoliter_per_milligram` (constant) | `{1.0e-12, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-12 m³/kg |
| `picoliter_per_milligram` (constant) | `{1.0e-9, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-09 m³/kg |
| `nanoliter_per_milligram` (constant) | `{0.000001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-06 m³/kg |
| `microliter_per_milligram` (constant) | `{0.001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.001 m³/kg |
| `milliliter_per_milligram` (constant) | `{1.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1 m³/kg |
| `centiliter_per_milligram` (constant) | `{10.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 10 m³/kg |
| `deciliter_per_milligram` (constant) | `{100.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 100 m³/kg |
| `decaliter_per_milligram` (constant) | `{10000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 10000 m³/kg |
| `hectoliter_per_milligram` (constant) | `{100000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 100000 m³/kg |
| `kiloliter_per_milligram` (constant) | `{1000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000 m³/kg |
| `megaliter_per_milligram` (constant) | `{1000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000 m³/kg |
| `gigaliter_per_milligram` (constant) | `{1000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000000000 m³/kg |
| `teraliter_per_milligram` (constant) | `{1000000000000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e15 m³/kg |
| `petaliter_per_milligram` (constant) | `{1.0e18, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e18 m³/kg |
| `exaliter_per_milligram` (constant) | `{1.0e21, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e21 m³/kg |
| `zettaliter_per_milligram` (constant) | `{1.0e24, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e24 m³/kg |
| `yottaliter_per_milligram` (constant) | `{1.0e27, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e27 m³/kg |
| `ronnaliter_per_milligram` (constant) | `{1.0e30, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e30 m³/kg |
| `quettaliter_per_milligram` (constant) | `{1.0e33, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e33 m³/kg |
| `cubic_meter_per_kilogram` (constant) | `{1.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1 m³/kg |
| `cubic_meter_per_gram` (constant) | `{1000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000 m³/kg |
| `cubic_meter_per_milligram` (constant) | `{1000000.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1000000 m³/kg |
| `cubic_centimeter_per_kilogram` (constant) | `{0.000001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-06 m³/kg |
| `cubic_centimeter_per_gram` (constant) | `{0.001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.001 m³/kg |
| `cubic_centimeter_per_milligram` (constant) | `{1.0, 0.0}` | `const SpecificVolumeUnit` | Equal to 1 m³/kg |
| `cubic_millimeter_per_kilogram` (constant) | `{1.0e-9, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-09 m³/kg |
| `cubic_millimeter_per_gram` (constant) | `{0.000001, 0.0}` | `const SpecificVolumeUnit` | Equal to 1e-06 m³/kg |
| `cubic_millimeter_per_milligram` (constant) | `{0.001, 0.0}` | `const SpecificVolumeUnit` | Equal to 0.001 m³/kg |
| `square_meter_per_kilogram` (constant) | `{1.0, 0.0}` | `const SpecificAreaUnit` | Equal to 1 m²/kg |
| `square_meter_per_gram` (constant) | `{1000.0, 0.0}` | `const SpecificAreaUnit` | Equal to 1000 m²/kg |
| `square_meter_per_milligram` (constant) | `{1000000.0, 0.0}` | `const SpecificAreaUnit` | Equal to 1000000 m²/kg |
| `square_centimeter_per_kilogram` (constant) | `{0.0001, 0.0}` | `const SpecificAreaUnit` | Equal to 0.0001 m²/kg |
| `square_centimeter_per_gram` (constant) | `{0.1, 0.0}` | `const SpecificAreaUnit` | Equal to 0.1 m²/kg |
| `square_centimeter_per_milligram` (constant) | `{100.0, 0.0}` | `const SpecificAreaUnit` | Equal to 100 m²/kg |
| `square_millimeter_per_kilogram` (constant) | `{0.000001, 0.0}` | `const SpecificAreaUnit` | Equal to 1e-06 m²/kg |
| `square_millimeter_per_gram` (constant) | `{0.001, 0.0}` | `const SpecificAreaUnit` | Equal to 0.001 m²/kg |
| `square_millimeter_per_milligram` (constant) | `{1.0, 0.0}` | `const SpecificAreaUnit` | Equal to 1 m²/kg |
| `mole_per_kilogram` (constant) | `{1.0, 0.0}` | `const MolarityMassUnit` | Equal to 1 mol/kg |
| `quectomole_per_kilogram` (constant) | `{1.0e-30, 0.0}` | `const MolarityMassUnit` | Equal to 1e-30 mol/kg |
| `rontomole_per_kilogram` (constant) | `{1.0e-27, 0.0}` | `const MolarityMassUnit` | Equal to 1e-27 mol/kg |
| `yoctomole_per_kilogram` (constant) | `{1.0e-24, 0.0}` | `const MolarityMassUnit` | Equal to 1e-24 mol/kg |
| `zeptomole_per_kilogram` (constant) | `{1.0e-21, 0.0}` | `const MolarityMassUnit` | Equal to 1e-21 mol/kg |
| `attomole_per_kilogram` (constant) | `{1.0e-18, 0.0}` | `const MolarityMassUnit` | Equal to 1e-18 mol/kg |
| `femtomole_per_kilogram` (constant) | `{1.0e-15, 0.0}` | `const MolarityMassUnit` | Equal to 1e-15 mol/kg |
| `picomole_per_kilogram` (constant) | `{1.0e-12, 0.0}` | `const MolarityMassUnit` | Equal to 1e-12 mol/kg |
| `nanomole_per_kilogram` (constant) | `{1.0e-9, 0.0}` | `const MolarityMassUnit` | Equal to 1e-09 mol/kg |
| `micromole_per_kilogram` (constant) | `{0.000001, 0.0}` | `const MolarityMassUnit` | Equal to 1e-06 mol/kg |
| `millimole_per_kilogram` (constant) | `{0.001, 0.0}` | `const MolarityMassUnit` | Equal to 0.001 mol/kg |
| `centimole_per_kilogram` (constant) | `{0.01, 0.0}` | `const MolarityMassUnit` | Equal to 0.01 mol/kg |
| `decimole_per_kilogram` (constant) | `{0.1, 0.0}` | `const MolarityMassUnit` | Equal to 0.1 mol/kg |
| `decamole_per_kilogram` (constant) | `{10.0, 0.0}` | `const MolarityMassUnit` | Equal to 10 mol/kg |
| `hectomole_per_kilogram` (constant) | `{100.0, 0.0}` | `const MolarityMassUnit` | Equal to 100 mol/kg |
| `kilomole_per_kilogram` (constant) | `{1000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000 mol/kg |
| `megamole_per_kilogram` (constant) | `{1000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000 mol/kg |
| `gigamole_per_kilogram` (constant) | `{1000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000 mol/kg |
| `teramole_per_kilogram` (constant) | `{1000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000000 mol/kg |
| `petamole_per_kilogram` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1e15 mol/kg |
| `examole_per_kilogram` (constant) | `{1.0e18, 0.0}` | `const MolarityMassUnit` | Equal to 1e18 mol/kg |
| `zettamole_per_kilogram` (constant) | `{1.0e21, 0.0}` | `const MolarityMassUnit` | Equal to 1e21 mol/kg |
| `yottamole_per_kilogram` (constant) | `{1.0e24, 0.0}` | `const MolarityMassUnit` | Equal to 1e24 mol/kg |
| `ronnamole_per_kilogram` (constant) | `{1.0e27, 0.0}` | `const MolarityMassUnit` | Equal to 1e27 mol/kg |
| `quettamole_per_kilogram` (constant) | `{1.0e30, 0.0}` | `const MolarityMassUnit` | Equal to 1e30 mol/kg |
| `mole_per_gram` (constant) | `{1000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000 mol/kg |
| `quectomole_per_gram` (constant) | `{1.0e-27, 0.0}` | `const MolarityMassUnit` | Equal to 1e-27 mol/kg |
| `rontomole_per_gram` (constant) | `{1.0e-24, 0.0}` | `const MolarityMassUnit` | Equal to 1e-24 mol/kg |
| `yoctomole_per_gram` (constant) | `{1.0e-21, 0.0}` | `const MolarityMassUnit` | Equal to 1e-21 mol/kg |
| `zeptomole_per_gram` (constant) | `{1.0e-18, 0.0}` | `const MolarityMassUnit` | Equal to 1e-18 mol/kg |
| `attomole_per_gram` (constant) | `{1.0e-15, 0.0}` | `const MolarityMassUnit` | Equal to 1e-15 mol/kg |
| `femtomole_per_gram` (constant) | `{1.0e-12, 0.0}` | `const MolarityMassUnit` | Equal to 1e-12 mol/kg |
| `picomole_per_gram` (constant) | `{1.0e-9, 0.0}` | `const MolarityMassUnit` | Equal to 1e-09 mol/kg |
| `nanomole_per_gram` (constant) | `{0.000001, 0.0}` | `const MolarityMassUnit` | Equal to 1e-06 mol/kg |
| `micromole_per_gram` (constant) | `{0.001, 0.0}` | `const MolarityMassUnit` | Equal to 0.001 mol/kg |
| `millimole_per_gram` (constant) | `{1.0, 0.0}` | `const MolarityMassUnit` | Equal to 1 mol/kg |
| `centimole_per_gram` (constant) | `{10.0, 0.0}` | `const MolarityMassUnit` | Equal to 10 mol/kg |
| `decimole_per_gram` (constant) | `{100.0, 0.0}` | `const MolarityMassUnit` | Equal to 100 mol/kg |
| `decamole_per_gram` (constant) | `{10000.0, 0.0}` | `const MolarityMassUnit` | Equal to 10000 mol/kg |
| `hectomole_per_gram` (constant) | `{100000.0, 0.0}` | `const MolarityMassUnit` | Equal to 100000 mol/kg |
| `kilomole_per_gram` (constant) | `{1000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000 mol/kg |
| `megamole_per_gram` (constant) | `{1000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000 mol/kg |
| `gigamole_per_gram` (constant) | `{1000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000000 mol/kg |
| `teramole_per_gram` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1e15 mol/kg |
| `petamole_per_gram` (constant) | `{1.0e18, 0.0}` | `const MolarityMassUnit` | Equal to 1e18 mol/kg |
| `examole_per_gram` (constant) | `{1.0e21, 0.0}` | `const MolarityMassUnit` | Equal to 1e21 mol/kg |
| `zettamole_per_gram` (constant) | `{1.0e24, 0.0}` | `const MolarityMassUnit` | Equal to 1e24 mol/kg |
| `yottamole_per_gram` (constant) | `{1.0e27, 0.0}` | `const MolarityMassUnit` | Equal to 1e27 mol/kg |
| `ronnamole_per_gram` (constant) | `{1.0e30, 0.0}` | `const MolarityMassUnit` | Equal to 1e30 mol/kg |
| `quettamole_per_gram` (constant) | `{1.0e33, 0.0}` | `const MolarityMassUnit` | Equal to 1e33 mol/kg |
| `mole_per_milligram` (constant) | `{1000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000 mol/kg |
| `quectomole_per_milligram` (constant) | `{1.0e-24, 0.0}` | `const MolarityMassUnit` | Equal to 1e-24 mol/kg |
| `rontomole_per_milligram` (constant) | `{1.0e-21, 0.0}` | `const MolarityMassUnit` | Equal to 1e-21 mol/kg |
| `yoctomole_per_milligram` (constant) | `{1.0e-18, 0.0}` | `const MolarityMassUnit` | Equal to 1e-18 mol/kg |
| `zeptomole_per_milligram` (constant) | `{1.0e-15, 0.0}` | `const MolarityMassUnit` | Equal to 1e-15 mol/kg |
| `attomole_per_milligram` (constant) | `{1.0e-12, 0.0}` | `const MolarityMassUnit` | Equal to 1e-12 mol/kg |
| `femtomole_per_milligram` (constant) | `{1.0e-9, 0.0}` | `const MolarityMassUnit` | Equal to 1e-09 mol/kg |
| `picomole_per_milligram` (constant) | `{0.000001, 0.0}` | `const MolarityMassUnit` | Equal to 1e-06 mol/kg |
| `nanomole_per_milligram` (constant) | `{0.001, 0.0}` | `const MolarityMassUnit` | Equal to 0.001 mol/kg |
| `micromole_per_milligram` (constant) | `{1.0, 0.0}` | `const MolarityMassUnit` | Equal to 1 mol/kg |
| `millimole_per_milligram` (constant) | `{1000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000 mol/kg |
| `centimole_per_milligram` (constant) | `{10000.0, 0.0}` | `const MolarityMassUnit` | Equal to 10000 mol/kg |
| `decimole_per_milligram` (constant) | `{100000.0, 0.0}` | `const MolarityMassUnit` | Equal to 100000 mol/kg |
| `decamole_per_milligram` (constant) | `{10000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 10000000 mol/kg |
| `hectomole_per_milligram` (constant) | `{100000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 100000000 mol/kg |
| `kilomole_per_milligram` (constant) | `{1000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000 mol/kg |
| `megamole_per_milligram` (constant) | `{1000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1000000000000 mol/kg |
| `gigamole_per_milligram` (constant) | `{1000000000000000.0, 0.0}` | `const MolarityMassUnit` | Equal to 1e15 mol/kg |
| `teramole_per_milligram` (constant) | `{1.0e18, 0.0}` | `const MolarityMassUnit` | Equal to 1e18 mol/kg |
| `petamole_per_milligram` (constant) | `{1.0e21, 0.0}` | `const MolarityMassUnit` | Equal to 1e21 mol/kg |
| `examole_per_milligram` (constant) | `{1.0e24, 0.0}` | `const MolarityMassUnit` | Equal to 1e24 mol/kg |
| `zettamole_per_milligram` (constant) | `{1.0e27, 0.0}` | `const MolarityMassUnit` | Equal to 1e27 mol/kg |
| `yottamole_per_milligram` (constant) | `{1.0e30, 0.0}` | `const MolarityMassUnit` | Equal to 1e30 mol/kg |
| `ronnamole_per_milligram` (constant) | `{1.0e33, 0.0}` | `const MolarityMassUnit` | Equal to 1e33 mol/kg |
| `quettamole_per_milligram` (constant) | `{1.0e36, 0.0}` | `const MolarityMassUnit` | Equal to 1e36 mol/kg |

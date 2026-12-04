# numerics

`numerics` solves ordinary differential equations, systems of nonlinear equations and linear systems, dense or sparse. It is Walnut's front end to Fizmo's numerics component, so the same solvers that run Arbor's and Sapling's simulations are available from any Walnut program.

```walnut
import module.numerics
```

Everything in `numerics` is in the namespace `std::numerics`. It uses [collections](collections.md), so importing `numerics` also makes that available. In every function, `T` can be any built-in float type. The solvers work in `double` internally, whatever `T` is.

## Contents

1. [Ordinary differential equations](#ordinary-differential-equations)
2. [Stopping at an event](#stopping-at-an-event)
3. [Mechanics](#mechanics)
4. [The solution](#the-solution)
5. [Nonlinear equations](#nonlinear-equations)
6. [Linear systems](#linear-systems)
7. [Errors](#errors)

## Ordinary differential equations

A system of equations y′ = f(t, y) is a function that takes the time and the current state and gives the rate of change of each component.

```walnut
import module.numerics
import module.io

using Vec = std::collections::Vector<double>;

function main() -> int {
    const auto: oscillator = [](double: t, Vec: y) -> Vec { return Vec(y[1], -y[0]); };
    const auto: s = std::numerics::solve<double>(oscillator, 0.0, Vec(1.0, 0.0), 10.0);
    std::io::println(`x(10) = ${s.final_state()[0]}`);
    std::io::println(`x(2.5) = ${s.at(2.5)[0]}`);
    return 0;
} end function main
```

| Function | |
|---|---|
| `solve<T>(f, t0, y0, t1, relative_tolerance = 1e-8, absolute_tolerance = 1e-10)` | Adaptive Dormand–Prince 5(4). The one to use for most problems |
| `solve_stiff<T>(f, t0, y0, t1, relative_tolerance = 1e-6, absolute_tolerance = 1e-9)` | Adaptive implicit solver for stiff problems, where `solve` would need tiny steps |
| `solve_fixed<T>(f, t0, y0, t1, steps, method = "rk4")` | `steps` equal steps of the named method |

The methods for `solve_fixed` are `"euler"`, `"midpoint"`, `"heun"`, `"rk4"`, `"backward euler"`, `"trapezoid"`, `"bdf2"` and `"implicit midpoint"`. The last four are implicit and solve a Newton system at every step.

A problem is stiff when it has parts that change on very different time scales, such as a chemical reaction with a fast and a slow step. If `solve` takes many thousands of steps for a smooth answer, try `solve_stiff`.

## Stopping at an event

`solve_until` stops the first time `event(t, y)` crosses zero. `direction` is `-1` to catch only falling crossings, `1` for rising ones and `0` (the default) for both. The stopping point is found to the solver's tolerance, not just to the nearest step.

```walnut
const auto: fall = [](double: t, Vec: y) -> Vec { return Vec(y[1], -9.81); };
const auto: ground = [](double: t, Vec: y) -> double { return y[0]; };
const auto: s = std::numerics::solve_until<double>(fall, 0.0, Vec(10.0, 0.0), 10.0, ground, -1);
std::io::println(`lands after ${s.final_time()} s`);
```

`stopped_by_event()` says whether the event happened before `t1`.

## Mechanics

`solve_symplectic` is for systems where the acceleration depends only on time, position and velocity, as in orbits and molecular dynamics. Its methods keep the energy of a conservative system from drifting, even over very long runs.

| Function | |
|---|---|
| `solve_symplectic<T>(acceleration, t0, q0, v0, t1, steps, method = "verlet")` | `steps` equal steps; `acceleration(t, q, v)` gives the acceleration of each coordinate |

The methods are `"verlet"` (2nd order), `"yoshida"` (4th order) and `"euler"` (symplectic Euler, 1st order). The states in the solution are the positions followed by the velocities, so with n coordinates, `state(i)[k]` is position `k` and `state(i)[n + k]` is its velocity.

```walnut
const auto: spring = [](double: t, Vec: q, Vec: v) -> Vec { return Vec(-q[0]); };
const auto: s = std::numerics::solve_symplectic<double>(spring, 0.0, Vec(1.0), Vec(0.0), 100.0, 10000, "yoshida");
```

## The solution

All the solvers give an `OdeSolution<T>`.

| Method | Gives |
|---|---|
| `ok()` | Whether the solver reached the end (or the event) |
| `message()` | Why it stopped early, when `ok()` is false |
| `size()` | The number of stored points, including the start |
| `time(i)`, `state(i)`, `rate(i)` | The time, state and rate of change at point `i` |
| `final_time()`, `final_state()` | The last point |
| `at(t)` | The state at any time between the start and the end, interpolated with cubic Hermite curves through the stored points and rates |
| `times()` | Every stored time |
| `component(k)` | Component `k` of the state at every stored time |
| `steps()`, `rejected()`, `evaluations()` | Accepted steps, rejected steps and calls to `f` |
| `stopped_by_event()` | Whether an event stopped the solver |
| `event_count()`, `event_time(i)`, `event_state(i)` | The events found |

`times()` and `component(k)` together are what to plot.

## Nonlinear equations

`newton` solves f(x) = 0 for a vector `x`, with the Jacobian worked out numerically.

```walnut
const auto: f = [](Vec: x) -> Vec { return Vec(x[0] * x[0] + x[1] * x[1] - 4.0, x[0] - x[1]); };
const Vec: root = std::numerics::newton<double>(f, Vec(1.0, 1.0));
```

| Function | |
|---|---|
| `newton<T>(f, x0, tolerance = 1e-12, max_iterations = 50)` | A root near `x0`. `f` must give as many values as `x` has |

## Linear systems

| Function | |
|---|---|
| `solve_linear<T>(a, b)` | x with a·x = b, by LU with partial pivoting; `a` is a `Vector` of rows |
| `SparseMatrix<T>(n)` | An empty n × n sparse matrix |
| `m.add(row, column, value)` | Adds `value` to an entry; adding to the same entry twice sums them |
| `m.size()`, `m.entries()` | n, and the number of entries added |
| `m.multiply(x)` | m·x |
| `m.solve(b, method)` | x with m·x = b |

The methods for `solve` are `"auto"` (a direct banded solve when the matrix is narrow, GMRES otherwise), `"banded"`, `"gmres"`, `"cg"` (conjugate gradients, for symmetric positive definite matrices) and `"bicgstab"`.

```walnut
std::numerics::SparseMatrix<double>: m = std::numerics::SparseMatrix<double>(100);
for (long int: i = 0; i < 100; ++i) {
    m.add(i, i, 2.0);
    if (i > 0) then { m.add(i, i - 1, -1.0); }
    if (i < 99) then { m.add(i, i + 1, -1.0); }
}
Vec: b;
for (long int: i = 0; i < 100; ++i) {
    b.push_back(1.0);
}
const Vec: x = m.solve(b, "cg");
```

## Errors

These throw a runtime error with a message saying what went wrong:

- a system function that gives a different number of values than the state has
- an unknown method name
- `newton` not converging within `max_iterations`
- a singular matrix in `solve_linear`, or a sparse solve that does not converge
- an index out of range in `time`, `state`, `rate`, `component` or `event_time`, or in `SparseMatrix::add`

A solver that cannot keep its step size above the smallest allowed does not throw: it gives a solution with `ok()` false and the points up to where it stopped.

## Reference

Every public name in `numerics`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::numerics`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `Float<T>` (concept) | | `bool` | True for the built-in float types, which every solver takes |
| `solve<T>` | `(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, const T&: relative_tolerance, const T&: absolute_tolerance)`<br>`(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1)` | `OdeSolution<T>` | Solves y′ = f(t, y) from `t0` to `t1` with adaptive Dormand–Prince 5(4), the one to use for most problems. The tolerances default to 1e-8 relative and 1e-10 absolute |
| `solve_stiff<T>` | `(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, const T&: relative_tolerance, const T&: absolute_tolerance)`<br>`(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1)` | `OdeSolution<T>` | Solves a stiff system with an adaptive implicit method, where `solve` would need tiny steps. The tolerances default to 1e-6 and 1e-9 |
| `solve_fixed<T>` | `(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, unsigned long int: steps, const string&: method)`<br>`(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, unsigned long int: steps)` | `OdeSolution<T>` | Solves with `steps` equal steps of a named method: `"euler"`, `"midpoint"`, `"heun"`, `"rk4"` (the default), `"backward euler"`, `"trapezoid"`, `"bdf2"` or `"implicit midpoint"` |
| `solve_until<T>` | `(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, function(T, std::collections::Vector<T>) -> T: event, long int: direction)`<br>`(function(T, std::collections::Vector<T>) -> std::collections::Vector<T>: f, const T&: t0, const std::collections::Vector<T>&: y0, const T&: t1, function(T, std::collections::Vector<T>) -> T: event)` | `OdeSolution<T>` | Solves until `event(t, y)` first crosses zero, or `t1`. `direction` is `-1` for falling crossings, `1` for rising and `0` for both |
| `solve_symplectic<T>` | `(function(T, std::collections::Vector<T>, std::collections::Vector<T>) -> std::collections::Vector<T>: acceleration, const T&: t0, const std::collections::Vector<T>&: q0, const std::collections::Vector<T>&: v0, const T&: t1, unsigned long int: steps, const string&: method)`<br>`(function(T, std::collections::Vector<T>, std::collections::Vector<T>) -> std::collections::Vector<T>: acceleration, const T&: t0, const std::collections::Vector<T>&: q0, const std::collections::Vector<T>&: v0, const T&: t1, unsigned long int: steps)` | `OdeSolution<T>` | Solves q″ = acceleration(t, q, v) with a method that keeps a conservative system's energy from drifting: `"verlet"` (the default), `"yoshida"` or `"euler"`. States are the positions followed by the velocities |
| `newton<T>` | `(function(std::collections::Vector<T>) -> std::collections::Vector<T>: f, const std::collections::Vector<T>&: x0, const T&: tolerance, unsigned long int: max_iterations)`<br>`(function(std::collections::Vector<T>) -> std::collections::Vector<T>: f, const std::collections::Vector<T>&: x0)` | `std::collections::Vector<T>` | A root of f(x) = 0 near `x0`, with the Jacobian worked out numerically. `tolerance` defaults to 1e-12 and `max_iterations` to 50 |
| `solve_linear<T>` | `(const std::collections::Vector<std::collections::Vector<T>>&: a, const std::collections::Vector<T>&: b)` | `std::collections::Vector<T>` | x with a·x = b, by LU with partial pivoting. `a` is a `Vector` of rows |

### `std::numerics::OdeSolution<T>` (class)

What every ODE solver gives: the stored points, their rates, and statistics about the run. `at(t)` interpolates between points.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `size` | `()` | `unsigned long int` | The number of stored points, including the start |
| `ok` | `()` | `bool` | Whether the solver reached the end (or the event) |
| `message` | `()` | `string` | Why it stopped early, when `ok()` is false |
| `steps` | `()` | `unsigned long int` | How many steps were accepted |
| `rejected` | `()` | `unsigned long int` | How many steps were rejected and retried smaller |
| `evaluations` | `()` | `unsigned long int` | How many times `f` was called |
| `stopped_by_event` | `()` | `bool` | Whether an event stopped the solver before `t1` |
| `time` | `(unsigned long int: i)` | `T` | The time of point `i` |
| `state` | `(unsigned long int: i)` | `std::collections::Vector<T>` | The state at point `i` |
| `rate` | `(unsigned long int: i)` | `std::collections::Vector<T>` | The rate of change at point `i` |
| `final_time` | `()` | `T` | The time of the last point |
| `final_state` | `()` | `std::collections::Vector<T>` | The state at the last point |
| `at` | `(const T&: time)` | `std::collections::Vector<T>` | The state at any time between the start and the end, interpolated with cubic Hermite curves |
| `times` | `()` | `std::collections::Vector<T>` | Every stored time |
| `component` | `(unsigned long int: k)` | `std::collections::Vector<T>` | Component `k` of the state at every stored time, ready to plot against `times()` |
| `event_count` | `()` | `unsigned long int` | How many events were found |
| `event_time` | `(unsigned long int: i)` | `T` | The time of event `i` |
| `event_state` | `(unsigned long int: i)` | `std::collections::Vector<T>` | The state at event `i` |

### `std::numerics::SparseMatrix<T>` (class)

An n × n sparse matrix built entry by entry, for large linear systems.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `SparseMatrix(...)` | `(unsigned long int: size)` | — | An empty `size` × `size` matrix |
| `add` | `(unsigned long int: row, unsigned long int: column, const T&: value)` | `void` | Adds `value` to an entry; adding to the same entry twice sums them |
| `size` | `()` | `unsigned long int` | n, the number of rows and columns |
| `entries` | `()` | `unsigned long int` | How many entries have been added |
| `multiply` | `(const std::collections::Vector<T>&: x)` | `std::collections::Vector<T>` | m·x |
| `solve` | `(const std::collections::Vector<T>&: b, const string&: method)` | `std::collections::Vector<T>` | x with m·x = b. `method` is `"auto"`, `"banded"`, `"gmres"`, `"cg"` (for symmetric positive definite matrices) or `"bicgstab"` |

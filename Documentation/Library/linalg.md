# linalg

`linalg` is linear algebra: vectors, matrices, quaternions and octonions, with determinants, inverses, decompositions, eigenvalues and eigenvectors, and the transforms used in graphics.

```walnut
import module.linalg
```

Everything is in the namespace `std::linalg`. Every type takes its element type as the template parameter `T`, and `T` has to be a real float type, such as `float`, `short float`, `double` or `std::math::BigFloat` (or a type of your own that [counts as a float](core.md#extending-a-trait)). An integer type is an error when the type is used:

```
std::linalg::Vector3<int>: v;
```

```
Assertion Error: static assertion failed: linalg vectors need a real float type, such as float or double, not an integer or other type
```

## A first example

```walnut
import module.io
import module.linalg

using std::linalg::Vector3;
using std::linalg::Matrix3;

function main() -> int {
    Vector3<float>: a(1.0, 2.0, 3.0);
    Vector3<float>: b(4.0, 5.0, 6.0);
    std::io::println(a + b, " ", a.dot(b), " ", a.cross(b), " ", 2.0 * a);

    Matrix3<float>: m(2, -1, 0, -1, 2, -1, 0, -1, 2);
    std::io::println(m.determinant(), " ", m.rank(), " ", m.trace());
    auto: e = m.symmetric_eigen();
    std::io::println(e.values[0] < e.values[1], " ", (m.to_dyn() * e.vector(0) - e.vector(0) * e.values[0]).norm_inf() < 1.0e-20);
    return 0;
} end function main
```

This prints `(5, 7, 9) 32 (-3, 6, -3) (2, 4, 6)`, then `4 3 6`, then `1 1`.

## The types

| Type | What it is |
|---|---|
| `Vector2<T>`, `Vector3<T>`, `Vector4<T>` | Small vectors with the fields `x`, `y`, `z` and `w` |
| `VectorN<T, N>` | A vector of `N` components, where `N` is known when compiling |
| `DynVector<T>` | A vector whose size is chosen at run time |
| `Matrix<T, R, C>` | An `R`-by-`C` matrix, where `R` and `C` are known when compiling |
| `SquareMatrix<T, N>` | `Matrix<T, N, N>` |
| `Matrix2<T>`, `Matrix3<T>`, `Matrix4<T>` | `Matrix<T, 2, 2>`, `Matrix<T, 3, 3>`, `Matrix<T, 4, 4>` |
| `Matrix2x3<T>`, `Matrix3x2<T>`, `Matrix3x4<T>`, `Matrix4x3<T>` | The rectangular sizes with those names |
| `DynMatrix<T>` | A matrix whose size is chosen at run time |
| `KVector<T, K, N>` | A k-vector: a grade-`K` element of the exterior algebra of `N` dimensions, with C(N, K) components |
| `Bivector<T, N>`, `Trivector<T, N>`, `Pseudoscalar<T, N>` | `KVector<T, 2, N>`, `KVector<T, 3, N>` and `KVector<T, N, N>` |
| `Quaternion<T>` | A quaternion `w + xi + yj + zk`, used for 3D rotations |
| `Octonion<T>` | An octonion, with the eight components `e[0]` to `e[7]` |
| `LUDecomposition<T>`, `QRDecomposition<T>`, `SymmetricEigen<T>`, `SingularValueDecomposition<T>` | Results of the decompositions below |
| `AxisAngle<T>` | An axis and an angle, from `Quaternion::to_axis_angle()` |

Mistakes that can only be found while the program runs, such as a `DynMatrix` product with mismatched sizes, an index out of range, or the inverse of a singular matrix, throw a `std::errors::linalg_error`. Its `what()` says what went wrong:

```walnut
import module.io
import module.linalg

function main() -> int {
    try {
        std::linalg::Matrix<float, 2, 2>: s(1, 2, 2, 4);
        auto: bad = s.inverse();
    } catch (const std::errors::linalg_error&: err) {
        std::io::println("error: ", err.what());
    }
    return 0;
} end function main
```

This prints `error: inverse() of a singular matrix: its determinant is 0`.

## Vectors

`Vector2`, `Vector3` and `Vector4` are made from their components, `Vector3<float>(1.0, 2.0, 3.0)`; with no arguments every component is 0. `VectorN<T, N>` is made from exactly `N` values, `VectorN<float, 4>(1, 2, 3, 4)`, or from an `array[N] T`. `DynVector<T>(n)` has `n` zeros, `DynVector<T>(n, value)` has `n` copies of `value`, and `DynVector<T>(values)` copies a `std::collections::Vector<T>`.

**Making one**

| Written | Gives |
|---|---|
| `V::zero()`, `V::one()`, `V::filled(value)` | All 0, all 1, or all `value` (`DynVector` takes the size first: `DynVector<T>::zero(n)`) |
| `Vector3<T>::unit_x()`, `unit_y()`, `unit_z()`, and `unit_w()` on `Vector4` | A unit vector along one axis |
| `VectorN<T, N>::unit(axis)`, `DynVector<T>::unit(n, axis)` | A unit vector along axis number `axis` |
| `Vector2<T>::from_angle(radians)` | `(cos, sin)` of the angle |

**Operators.** `+`, `-`, `*` and `/` work between two vectors of the same type, component by component. `*` and `/` also take a scalar, on either side for `*`: `v * 2.0`, `2.0 * v`. Unary `-`, `+=`, `-=`, `*=`, `/=`, `==` and `!=` work as expected. `v[i]` and `v.at(i)` reach component `i`, and an index out of range throws.

**Methods** (on every vector type)

| Method | Gives |
|---|---|
| `dot(o)` | The dot product |
| `length()`, `magnitude()`, `norm()` | The Euclidean length |
| `length_squared()` | The length squared, which skips the square root |
| `norm_1()`, `norm_inf()`, `norm_p(p)` | The sum of absolute values, the largest absolute value, and the p-norm (`VectorN` and `DynVector`) |
| `normalized()`, `normalize()` | A copy with length 1, or the same change made in place. A zero vector stays zero |
| `is_normalized()`, `is_zero()` | Whether the length is 1, or every component is 0 |
| `distance(o)`, `distance_squared(o)` | The distance to another point |
| `lerp(o, t)` | The point `t` of the way from this one to `o` |
| `angle_to(o)` | The angle between the two, in radians |
| `project_onto(o)`, `reject_from(o)` | The part along `o`, and the part at right angles to it |
| `reflect(normal)` | The reflection off a surface with that unit normal |
| `min(o)`, `max(o)`, `abs()`, `clamp(lo, hi)` | Component by component |
| `sum()`, `product()`, `min_component()`, `max_component()` | Over the components; `mean()`, `argmin()` and `argmax()` on `VectorN` and `DynVector` |
| `approx_equal(o)`, `approx_equal(o, tolerance)` | Whether every component is within a small tolerance |
| `to_string()` | Text such as `(1, 2, 3)` |

**Extra methods by type**

| Type | Methods |
|---|---|
| `Vector2` | `cross(o)` and `perp_dot(o)` (the 2D cross product, a scalar), `perpendicular()`, `angle()`, `rotated(radians)`, `extend(z)` (gives a `Vector3`) |
| `Vector3` | `cross(o)`, `triple(b, c)` (the scalar triple product), `rotated(axis, radians)`, `any_perpendicular()`, `xy()`, `extend(w)` (gives a `Vector4`) |
| `Vector4` | `xyz()`, `xy()`, `project()` (divides by `w`) |
| `VectorN` | `cross(o)` when `N` is 3, `outer(o)` (gives a `Matrix<T, N, N>`), `to_dyn()`, `VectorN::from_dyn(d)`, `begin()`/`end()` for `for` loops |
| `DynVector` | `size()`, `empty()`, `push_back(x)`, `resize(n)`, `values()`, `cross(o)` for size 3, `outer(o)` (gives a `DynMatrix`), `begin()`/`end()` |

`Vector2`, `Vector3` and `Vector4` also have `to_vector()` (a `VectorN`) and `to_dyn()` (a `DynVector`).

## Matrices

`Matrix<T, R, C>` with no arguments is all zeros. It can be made from `R * C` values, row by row, from an `array[R * C] T`, or with `from_rows`, `from_columns`, `diagonal`, `identity`, `zero` or `filled`. `m(r, c)` and `m.at(r, c)` reach the element in row `r` and column `c`; both are checked.

```walnut
import module.io
import module.linalg

using std::linalg::Matrix;

function main() -> int {
    Matrix<float, 2, 3>: a(1, 2, 3, 4, 5, 6);
    auto: product = a * a.transpose();
    std::io::println(product, " ", product.determinant());
    std::io::println(product.inverse());
    std::io::println(a.rank(), " ", a.row(1), " ", a.column(2));
    return 0;
} end function main
```

`product` is the 2-by-2 matrix `[[14, 32], [32, 77]]`, with determinant `54`. `rank()` is `2`, `row(1)` is `(4, 5, 6)` and `column(2)` is `(3, 6)`.

`DynMatrix<T>(rows, cols)` is the same with sizes chosen at run time, and `DynMatrix<T>(rows, cols, value)` fills it. It is also made with `identity(n)`, `zero(rows, cols)`, `filled(rows, cols, value)`, `diagonal(values)`, `from_rows(list)`, `from_columns(list)` and `from_values(rows, cols, values)`. A `Matrix` converts with `to_dyn()`, and back with `Matrix<T, R, C>::from_dyn(d)`, which checks the size.

**Operators.** `+`, `-` and unary `-` work between matrices of the same size. `*` with a scalar works on either side, and `/` divides by one. `*` with another matrix is the matrix product: a `Matrix<T, R, C>` times a `Matrix<T, C, K>` gives a `Matrix<T, R, K>`, so a product of the wrong sizes doesn't compile. A matrix times a vector of the right size gives a vector, and this includes `Matrix2 * Vector2`, `Matrix3 * Vector3` and `Matrix4 * Vector4`. `+=`, `-=`, `*=`, `/=`, `==` and `!=` work too.

**Methods.** These are on both `Matrix` and `DynMatrix`. Some need a square matrix; on a `Matrix` that is checked when compiling, and on a `DynMatrix` it throws.

| Method | Gives |
|---|---|
| `rows()`, `cols()`, `size()`, `is_square()` | The shape |
| `row(i)`, `column(j)`, `set_row(i, v)`, `set_column(j, v)`, `swap_rows(a, b)`, `swap_columns(a, b)` | Rows and columns |
| `transpose()` | The transpose |
| `trace()` | The sum of the diagonal |
| `determinant()` | The determinant. Up to 3-by-3 it uses the formula; above that, LU with partial pivoting |
| `inverse()` | The inverse. Throws when the matrix is singular |
| `is_invertible()`, `is_singular()` | Whether it has an inverse |
| `rank()` | The rank |
| `solve(b)` | The `x` with `m * x == b`, for a vector `b` (or a `DynMatrix` of right-hand sides on a `DynMatrix`) |
| `least_squares(b)` | The `x` that makes `m * x` closest to `b`, for a matrix with more rows than columns |
| `power(n)` | `m` multiplied by itself `n` times; a negative `n` uses the inverse |
| `minor(r, c)`, `cofactor(r, c)`, `adjugate()` | The minor, cofactor and adjugate. `DynMatrix` also has `cofactor_matrix()` and `without(r, c)` |
| `hadamard(o)` | The product element by element. `DynMatrix` also has `kronecker(o)` |
| `frobenius_norm()`, `norm()`, `norm_1()`, `norm_inf()`, `norm_2()`, `max_abs()` | Matrix norms (`norm_2` is the largest singular value) |
| `condition_number()` | The ratio of the largest to the smallest singular value |
| `is_symmetric()`, `is_diagonal()`, `is_identity()`, `is_upper_triangular()`, `is_lower_triangular()`, `is_orthogonal()`, `is_positive_definite()` | Tests of the matrix's shape |
| `approx_equal(o)`, `approx_equal(o, tolerance)` | Whether every element is within a tolerance |
| `to_string()` | Text such as `[[1, 2], [3, 4]]` |

**Decompositions and eigenvalues**

| Method | Gives |
|---|---|
| `lu()` | An `LUDecomposition<T>` with `lower`, `upper`, `permutation`, `sign` and `singular`, and the methods `determinant()`, `solve(b)`, `inverse()` and `permutation_matrix()`. `permutation_matrix() * m == lower * upper` |
| `qr()` | A `QRDecomposition<T>` with `q` (orthogonal) and `r` (upper triangular), by Householder reflections. `q * r == m` |
| `cholesky()` | The lower triangular `l` with `l * l.transpose() == m`, for a symmetric positive-definite matrix |
| `svd()` | A `SingularValueDecomposition<T>` with `u`, `singular_values` (largest first) and `v` |
| `singular_values()` | The singular values, largest first |
| `pseudo_inverse()` | The Moore-Penrose pseudo-inverse; a `Matrix<T, R, C>` gives a `Matrix<T, C, R>` |
| `null_space()` | A `DynMatrix` whose columns span the null space (`DynMatrix` only) |
| `row_echelon()` | The reduced row echelon form (`DynMatrix` only) |
| `symmetric_eigen()` | For a symmetric matrix: a `SymmetricEigen<T>` with `values` (smallest first) and `vectors` (one unit eigenvector per column, also reached with `vector(i)`), by the Jacobi method |
| `eigenvalues()` | Every eigenvalue of any square matrix, as a `std::collections::Vector<std::math::Complex<T>>` sorted by real part, by Hessenberg reduction and the shifted QR algorithm |
| `real_eigenvalues()` | Just the real ones, as a `DynVector<T>` |
| `eigenvector(value)` | A unit eigenvector for that eigenvalue, by inverse iteration |
| `eigenvectors()` | A `DynMatrix` with one unit eigenvector per column, one for each real eigenvalue |

```walnut
import module.io
import module.linalg

function main() -> int {
    std::linalg::Matrix3<float>: rotation(0, -1, 0, 1, 0, 0, 0, 0, 1);
    auto: values = rotation.eigenvalues();
    for (unsigned long int: i = 0; i < values.size(); ++i) {
        std::io::println(values[i].real(), " ", values[i].imaginary());
    }
    return 0;
} end function main
```

A quarter turn about the z axis has the eigenvalues `-i`, `i` and `1`, so this prints `0 -1`, `0 1` and `1 0`.

## Transforms

These free functions make the matrices used in 2D and 3D graphics. The 4-by-4 ones work on column vectors, `m * v`.

| Function | Gives |
|---|---|
| `rotation2(radians)` | A 2D rotation as a `Matrix<T, 2, 2>` |
| `rotation3(axis, radians)` | A rotation about `axis` as a `Matrix<T, 3, 3>` |
| `rotation(axis, radians)`, `rotation_x(radians)`, `rotation_y(radians)`, `rotation_z(radians)` | 4-by-4 rotations |
| `translation(offset)` | A 4-by-4 translation by a `Vector3` |
| `scaling(factors)`, `scaling(factor)` | A 4-by-4 scale |
| `look_at(eye, target, up)` | A view matrix, as in OpenGL |
| `perspective(fov_y, aspect, near_plane, far_plane)` | A perspective projection |
| `orthographic(left, right, bottom, top, near_plane, far_plane)` | An orthographic projection |
| `transform_point(m, p)`, `transform_direction(m, d)` | A `Vector3` moved by a 4-by-4 matrix, as a point (with `w = 1`, then divided by `w`) or a direction (with `w = 0`) |

When `T` can't be worked out from a plain number, give it: `std::linalg::rotation2<float>(0.5)`.

## K-vectors

A `KVector<T, K, N>` has one component for each set of `K` increasing axis indices out of `N`, in lexicographic order. A bivector in 3D, `KVector<T, 2, 3>`, has the components e01, e02 and e12. A `KVector<T, 1, N>` is an ordinary vector, a `KVector<T, 0, N>` is a scalar, and a `KVector<T, N, N>` is a pseudoscalar.

It is made with no arguments (all zeros), from its C(N, K) components, from an array, or with `zero()`, `unit(component)`, `from_vector(v)` (for `K` = 1) and `of_scalar(x)` (for `K` = 0).

| Method | Gives |
|---|---|
| `size()`, `grade()`, `dimension()` | C(N, K), `K` and `N` |
| `kv[i]`, `component(i)` | Component `i`, checked |
| `at(i, j, ...)` | The component for those `K` axis indices, which have to increase |
| `indices_of(i)`, `component_of(indices)` | Convert between a component number and its axis indices |
| `wedge(o)` | The exterior (wedge) product with a `KVector<T, J, N>`, a `KVector<T, K + J, N>` |
| `hodge()` | The Hodge dual, a `KVector<T, N - K, N>` |
| `dot(o)`, `norm()`, `norm_squared()`, `magnitude()`, `normalized()`, `is_zero()`, `approx_equal(o)` | Sizes, with the Euclidean metric |
| `scalar()`, `to_vector()` | The single value of a 0-vector or pseudoscalar, and a 1-vector as a `VectorN` |
| `to_string()` | Text such as `-3 e01 + -6 e02 + -3 e12` |

`+`, `-`, unary `-`, `*` and `/` by a scalar (on either side for `*`), the compound forms, `==` and `!=` work as for vectors. The free functions `wedge(a, b)` take two k-vectors, two `VectorN`s, or two `Vector2`, `Vector3` or `Vector4`s, and `hodge(v)` is the method as a function.

```walnut
import module.io
import module.linalg

using std::linalg::Vector3;

function main() -> int {
    Vector3<float>: a(1.0, 2.0, 3.0);
    Vector3<float>: b(4.0, 5.0, 6.0);
    auto: plane = std::linalg::wedge(a, b);
    std::io::println(plane);
    std::io::println(plane.hodge(), " and ", a.cross(b));
    return 0;
} end function main
```

This prints `-3 e01 + -6 e02 + -3 e12`, then `-3 e0 + 6 e1 + -3 e2 and (-3, 6, -3)`: in 3D the Hodge dual of a wedge product is the cross product.

## Quaternions

A `Quaternion<T>` has the fields `w`, `x`, `y` and `z`. With no arguments it is the identity `1 + 0i + 0j + 0k`. It is also made from its four components, from a scalar and a `Vector3`, or with:

| Written | Gives |
|---|---|
| `Quaternion<T>::identity()`, `zero()` | The identity, or all zeros |
| `from_axis_angle(axis, radians)` | A rotation about `axis` |
| `from_euler(roll, pitch, yaw)`, `from_euler(angles)` | A rotation from Euler angles (x, then y, then z) |
| `from_matrix(m)` | The rotation in a `Matrix3` |
| `from_to(a, b)` | The shortest rotation that turns direction `a` into direction `b` |
| `look_rotation(forward, up)` | A rotation that points along `forward` |

`+`, `-`, `*` (the Hamilton product), scalar `*` and `/`, `/` by another quaternion, `==`, `!=` and the compound forms all work. `q * v` with a `Vector3` rotates it.

| Method | Gives |
|---|---|
| `rotate(v)` | `v` rotated |
| `conjugate()`, `inverse()`, `normalized()`, `normalize()` | The usual operations |
| `norm()`, `length()`, `norm_squared()`, `dot(o)`, `is_normalized()` | Sizes |
| `scalar_part()`, `vector_part()` | `w`, and `(x, y, z)` as a `Vector3` |
| `angle()`, `axis()`, `to_axis_angle()` | The rotation as an angle and axis |
| `to_euler()` | `(roll, pitch, yaw)` as a `Vector3` |
| `to_matrix3()`, `to_matrix4()` | The rotation as a matrix |
| `slerp(o, t)`, `nlerp(o, t)` | Spherical and normalized linear interpolation, taking the shorter way round |
| `exp()`, `log()`, `pow(p)` | The quaternion exponential, logarithm and power |
| `angle_to(o)` | The angle of the rotation between the two |
| `approx_equal(o)`, `same_rotation(o)` | Equality within a tolerance; `same_rotation` also accepts `-o`, which is the same rotation |
| `to_vector()`, `to_string()` | `(x, y, z, w)` as a `Vector4`, and text such as `(1 + 0i + 0j + 0k)` |

```walnut
import module.io
import module.linalg

using std::linalg::Quaternion;
using std::linalg::Vector3;

function main() -> int {
    auto: quarter = Quaternion<float>::from_axis_angle(Vector3<float>::unit_z(), std::linalg::detail::pi<float>() / 2.0);
    std::io::println(quarter.rotate(Vector3<float>(1, 0, 0)).approx_equal(Vector3<float>(0, 1, 0)));
    std::io::println(Quaternion<float>::identity().slerp(quarter, 0.5).angle() * 4.0);
    return 0;
} end function main
```

This prints `1`, then pi (a half-way rotation is an eighth of a turn).

## Octonions

An `Octonion<T>` holds the eight components `e[0]` to `e[7]`, also reached with `o[i]`. It is made from eight values, from an `array[8] T`, or from two quaternions (the Cayley-Dickson halves), and with `zero()`, `one()`, `unit(i)` and `real_value(x)`. Multiplication follows the Cayley-Dickson construction: it is neither commutative nor associative, but the norm is multiplicative, so `(a * b).norm()` equals `a.norm() * b.norm()`.

| Method | Gives |
|---|---|
| `real()`, `imaginary()` | `e[0]`, and the other seven as a `VectorN<T, 7>` |
| `first_half()`, `second_half()` | The two quaternion halves |
| `conjugate()`, `inverse()`, `normalized()` | The usual operations; `a / b` is `a * b.inverse()` |
| `norm()`, `norm_squared()`, `dot(o)` | Sizes |
| `approx_equal(o)`, `to_string()` | As for the other types |

## Free functions

For code that reads better as functions, `dot`, `length`, `length_squared`, `distance`, `normalize`, `lerp`, `angle_between`, `project` and `reflect` take every vector type; `cross(a, b)` takes `Vector2`, `Vector3`, `VectorN` and `DynVector`; `triple_product(a, b, c)` and `outer(a, b)` work as their methods do. `transpose`, `determinant`, `inverse`, `trace`, `rank`, `eigenvalues` and `eigenvectors` take a `Matrix` or a `DynMatrix`, and `dot`, `slerp` and `nlerp` take quaternions.

## Reference

Every public name in `linalg`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::linalg_error` (class)

Thrown for mismatched sizes, a singular matrix, an index out of range, or a decomposition that doesn't exist.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `linalg_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::linalg`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `operator*` | `(const T&: k, const Vector2<T>&: v)`<br>`(const T&: k, const Vector3<T>&: v)`<br>`(const T&: k, const Vector4<T>&: v)`<br>`(const T&: k, const VectorN<T, N>&: v)`<br>`(const T&: k, const DynVector<T>&: v)`<br>`(const T&: k, const KVector<T, K, N>&: v)`<br>`(const T&: k, const DynMatrix<T>&: m)`<br>`(const T&: k, const Matrix<T, R, C>&: m)`<br>`(const Matrix<T, 2, 2>&: m, const Vector2<T>&: v)`<br>`(const Matrix<T, 3, 3>&: m, const Vector3<T>&: v)`<br>`(const Matrix<T, 4, 4>&: m, const Vector4<T>&: v)`<br>`(const T&: k, const Quaternion<T>&: q)`<br>`(const T&: k, const Octonion<T>&: o)` | `Vector2<T>`<br>`Vector3<T>`<br>`Vector4<T>`<br>`VectorN<T, N>`<br>`DynVector<T>`<br>`KVector<T, K, N>`<br>`DynMatrix<T>`<br>`Matrix<T, R, C>`<br>`Quaternion<T>`<br>`Octonion<T>` | A number times a vector, matrix, k-vector or quaternion |
| `Bivector<T, N>` (type) | | `KVector<T, 2, N>` | `KVector<T, 2, N>` |
| `Trivector<T, N>` (type) | | `KVector<T, 3, N>` | `KVector<T, 3, N>` |
| `Pseudoscalar<T, N>` (type) | | `KVector<T, N, N>` | `KVector<T, N, N>` |
| `wedge<T, A, B, N>` | `(const KVector<T, A, N>&: a, const KVector<T, B, N>&: b)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const Vector2<T>&: a, const Vector2<T>&: b)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b)`<br>`(const Vector4<T>&: a, const Vector4<T>&: b)` | `KVector<T, A + B, N>`<br>`KVector<T, 2, N>`<br>`KVector<T, 2, 2>`<br>`KVector<T, 2, 3>`<br>`KVector<T, 2, 4>` | The exterior (wedge) product of two vectors or k-vectors |
| `hodge<T, K, N>` | `(const KVector<T, K, N>&: v)` | `KVector<T, N - K, N>` | The Hodge dual of a k-vector |
| `SquareMatrix<T, N>` (type) | | `Matrix<T, N, N>` | `Matrix<T, N, N>` |
| `Matrix2<T>` (type) | | `Matrix<T, 2, 2>` | `Matrix<T, 2, 2>` |
| `Matrix3<T>` (type) | | `Matrix<T, 3, 3>` | `Matrix<T, 3, 3>` |
| `Matrix4<T>` (type) | | `Matrix<T, 4, 4>` | `Matrix<T, 4, 4>` |
| `Matrix2x3<T>` (type) | | `Matrix<T, 2, 3>` | `Matrix<T, 2, 3>` |
| `Matrix3x2<T>` (type) | | `Matrix<T, 3, 2>` | `Matrix<T, 3, 2>` |
| `Matrix3x4<T>` (type) | | `Matrix<T, 3, 4>` | `Matrix<T, 3, 4>` |
| `Matrix4x3<T>` (type) | | `Matrix<T, 4, 3>` | `Matrix<T, 4, 3>` |
| `transform_point<T>` | `(const Matrix<T, 4, 4>&: m, const Vector3<T>&: p)` | `Vector3<T>` | A point moved by a 3×3 or 4×4 transform, translation included |
| `transform_direction<T>` | `(const Matrix<T, 4, 4>&: m, const Vector3<T>&: d)` | `Vector3<T>` | A direction turned by a transform, without translation |
| `rotation2<T>` | `(const T&: radians)` | `Matrix<T, 2, 2>` | A 2×2 rotation by an angle in radians |
| `rotation3<T>` | `(const Vector3<T>&: axis, const T&: radians)` | `Matrix<T, 3, 3>` | A 3×3 rotation about an axis |
| `translation<T>` | `(const Vector3<T>&: offset)` | `Matrix<T, 4, 4>` | A 4×4 translation |
| `scaling<T>` | `(const Vector3<T>&: factors)`<br>`(const T&: factor)` | `Matrix<T, 4, 4>` | A scaling matrix |
| `rotation<T>` | `(const Vector3<T>&: axis, const T&: radians)` | `Matrix<T, 4, 4>` | A 4×4 rotation about an axis |
| `rotation_x<T>` | `(const T&: radians)` | `Matrix<T, 4, 4>` | A 4×4 rotation about x |
| `rotation_y<T>` | `(const T&: radians)` | `Matrix<T, 4, 4>` | A 4×4 rotation about y |
| `rotation_z<T>` | `(const T&: radians)` | `Matrix<T, 4, 4>` | A 4×4 rotation about z |
| `look_at<T>` | `(const Vector3<T>&: eye, const Vector3<T>&: target, const Vector3<T>&: up)` | `Matrix<T, 4, 4>` | A view matrix looking from `eye` at `target` |
| `perspective<T>` | `(const T&: fov_y, const T&: aspect, const T&: near_plane, const T&: far_plane)` | `Matrix<T, 4, 4>` | A perspective projection matrix |
| `orthographic<T>` | `(const T&: left, const T&: right, const T&: bottom, const T&: top, const T&: near_plane, const T&: far_plane)` | `Matrix<T, 4, 4>` | An orthographic projection matrix |
| `dot<T>` | `(const Vector2<T>&: a, const Vector2<T>&: b)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b)`<br>`(const Vector4<T>&: a, const Vector4<T>&: b)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b)`<br>`(const Quaternion<T>&: a, const Quaternion<T>&: b)` | `T` | The dot product |
| `length<T>` | `(const Vector2<T>&: v)`<br>`(const Vector3<T>&: v)`<br>`(const Vector4<T>&: v)`<br>`(const VectorN<T, N>&: v)`<br>`(const DynVector<T>&: v)` | `T` | The length |
| `length_squared<T>` | `(const Vector2<T>&: v)`<br>`(const Vector3<T>&: v)`<br>`(const Vector4<T>&: v)`<br>`(const VectorN<T, N>&: v)`<br>`(const DynVector<T>&: v)` | `T` | The length squared |
| `distance<T>` | `(const Vector2<T>&: a, const Vector2<T>&: b)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b)`<br>`(const Vector4<T>&: a, const Vector4<T>&: b)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b)` | `T` | The distance between two points |
| `normalize<T>` | `(const Vector2<T>&: v)`<br>`(const Vector3<T>&: v)`<br>`(const Vector4<T>&: v)`<br>`(const VectorN<T, N>&: v)`<br>`(const DynVector<T>&: v)` | `Vector2<T>`<br>`Vector3<T>`<br>`Vector4<T>`<br>`VectorN<T, N>`<br>`DynVector<T>` | The same direction with length 1 |
| `lerp<T>` | `(const Vector2<T>&: a, const Vector2<T>&: b, const T&: t)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b, const T&: t)`<br>`(const Vector4<T>&: a, const Vector4<T>&: b, const T&: t)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b, const T&: t)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b, const T&: t)` | `Vector2<T>`<br>`Vector3<T>`<br>`Vector4<T>`<br>`VectorN<T, N>`<br>`DynVector<T>` | Part way from `a` to `b` |
| `angle_between<T>` | `(const Vector2<T>&: a, const Vector2<T>&: b)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b)`<br>`(const Vector4<T>&: a, const Vector4<T>&: b)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b)` | `T` | The angle between two vectors in radians |
| `project<T>` | `(const Vector2<T>&: v, const Vector2<T>&: onto)`<br>`(const Vector3<T>&: v, const Vector3<T>&: onto)`<br>`(const Vector4<T>&: v, const Vector4<T>&: onto)`<br>`(const VectorN<T, N>&: v, const VectorN<T, N>&: onto)`<br>`(const DynVector<T>&: v, const DynVector<T>&: onto)` | `Vector2<T>`<br>`Vector3<T>`<br>`Vector4<T>`<br>`VectorN<T, N>`<br>`DynVector<T>` | The projection of `a` onto `b` |
| `reflect<T>` | `(const Vector2<T>&: v, const Vector2<T>&: normal)`<br>`(const Vector3<T>&: v, const Vector3<T>&: normal)`<br>`(const Vector4<T>&: v, const Vector4<T>&: normal)`<br>`(const VectorN<T, N>&: v, const VectorN<T, N>&: normal)`<br>`(const DynVector<T>&: v, const DynVector<T>&: normal)` | `Vector2<T>`<br>`Vector3<T>`<br>`Vector4<T>`<br>`VectorN<T, N>`<br>`DynVector<T>` | A vector reflected off a surface with that normal |
| `cross<T>` | `(const Vector2<T>&: a, const Vector2<T>&: b)`<br>`(const Vector3<T>&: a, const Vector3<T>&: b)`<br>`(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b)` | `T`<br>`Vector3<T>`<br>`VectorN<T, N>`<br>`DynVector<T>` | The cross product |
| `triple_product<T>` | `(const Vector3<T>&: a, const Vector3<T>&: b, const Vector3<T>&: c)` | `T` | a · (b × c) |
| `outer<T, N>` | `(const VectorN<T, N>&: a, const VectorN<T, N>&: b)`<br>`(const DynVector<T>&: a, const DynVector<T>&: b)` | `Matrix<T, N, N>`<br>`DynMatrix<T>` | The outer product |
| `transpose<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `Matrix<T, C, R>`<br>`DynMatrix<T>` | A matrix with rows and columns swapped |
| `determinant<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `T` | The determinant |
| `inverse<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `Matrix<T, R, C>`<br>`DynMatrix<T>` | The inverse of a matrix or quaternion |
| `trace<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `T` | The sum of the diagonal |
| `rank<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `unsigned long int` | The rank |
| `eigenvalues<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `std::collections::Vector<std::math::Complex<T>>` | The eigenvalues |
| `eigenvectors<T, R, C>` | `(const Matrix<T, R, C>&: m)`<br>`(const DynMatrix<T>&: m)` | `DynMatrix<T>` | The eigenvectors |
| `slerp<T>` | `(const Quaternion<T>&: a, const Quaternion<T>&: b, const T&: t)` | `Quaternion<T>` | Spherical interpolation between two quaternions |
| `nlerp<T>` | `(const Quaternion<T>&: a, const Quaternion<T>&: b, const T&: t)` | `Quaternion<T>` | Normalized linear interpolation between two quaternions |

### `std::linalg::Vector2<T>` (struct)

A 2D vector.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `T` | The x component |
| `y` (field) | | `T` | The y component |
| `Vector2(...)` | `()`<br>`(const T&: x_value, const T&: y_value)` | — | All zero, or the given components |
| `zero` (static) | `()` | `Vector2` | The zero vector |
| `one` (static) | `()` | `Vector2` | Every component 1 |
| `filled` (static) | `(const T&: value)` | `Vector2` | Every component set to `value` |
| `unit_x` (static) | `()` | `Vector2` | (1, 0, …) |
| `unit_y` (static) | `()` | `Vector2` | (0, 1, …) |
| `size` (static) | `()` | `unsigned long int` | How many components |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i`, checked |
| `operator+` | `(const Vector2&: o)` | `Vector2` | The sum |
| `operator-` | `(const Vector2&: o)`<br>`()` | `Vector2` | The difference, or the negation |
| `operator*` | `(const Vector2&: o)`<br>`(const T&: k)` | `Vector2` | Scaled by a number, or component by component |
| `operator/` | `(const Vector2&: o)`<br>`(const T&: k)` | `Vector2` | Divided by a number, or component by component |
| `operator+=` | `(const Vector2&: o)` | `Vector2&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Vector2&: o)` | `Vector2&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Vector2&: o)`<br>`(const T&: k)` | `Vector2&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const Vector2&: o)`<br>`(const T&: k)` | `Vector2&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Vector2&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Vector2&: o)` | `bool` | True when the two differ |
| `dot` | `(const Vector2&: o)` | `T` | The dot product |
| `length_squared` | `()` | `T` | The length squared, without a square root |
| `length` | `()` | `T` | The length |
| `magnitude` | `()` | `T` | The length |
| `normalized` | `()` | `Vector2` | The same direction with length 1 |
| `normalize` | `()` | `Vector2&` | Scales it to length 1 in place |
| `is_normalized` | `()` | `bool` | Whether its length is 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `distance` | `(const Vector2&: o)` | `T` | The distance to `o` |
| `distance_squared` | `(const Vector2&: o)` | `T` | The distance squared |
| `lerp` | `(const Vector2&: o, const T&: t)` | `Vector2` | Part way to `o`, `t` from 0 to 1 |
| `angle_to` | `(const Vector2&: o)` | `T` | The angle to `o` in radians |
| `project_onto` | `(const Vector2&: o)` | `Vector2` | Its projection onto `o` |
| `reject_from` | `(const Vector2&: o)` | `Vector2` | The part at right angles to `o` |
| `reflect` | `(const Vector2&: normal)` | `Vector2` | Reflected off a surface with that normal |
| `min` | `(const Vector2&: o)` | `Vector2` | The smaller of each component |
| `max` | `(const Vector2&: o)` | `Vector2` | The larger of each component |
| `abs` | `()` | `Vector2` | Each component made positive |
| `clamp` | `(const Vector2&: lo, const Vector2&: hi)` | `Vector2` | Each component clamped between two vectors |
| `sum` | `()` | `T` | The components added |
| `product` | `()` | `T` | The components multiplied |
| `min_component` | `()` | `T` | The smallest component |
| `max_component` | `()` | `T` | The largest component |
| `approx_equal` | `(const Vector2&: o, const T&: tolerance)`<br>`(const Vector2&: o)` | `bool` | Whether every component is within a tolerance |
| `to_vector` | `()` | `VectorN<T, 2>` | The components as a `Vector` |
| `to_dyn` | `()` | `DynVector<T>` | As a `DynVector` |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |
| `cross` | `(const Vector2&: o)` | `T` | The 2D cross product, a scalar |
| `perp_dot` | `(const Vector2&: o)` | `T` | The 2D cross product, a scalar |
| `perpendicular` | `()` | `Vector2` | Turned a quarter turn counterclockwise |
| `angle` | `()` | `T` | Its angle from the x axis in radians |
| `rotated` | `(const T&: radians)` | `Vector2` | Turned by an angle in radians |
| `from_angle` (static) | `(const T&: radians)` | `Vector2` | A unit vector at an angle |
| `extend` | `(const T&: z_value)` | `Vector3<T>` | A `Vector3` with this and `z` |

### `std::linalg::Vector3<T>` (struct)

A 3D vector.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `T` | The x component |
| `y` (field) | | `T` | The y component |
| `z` (field) | | `T` | The z component |
| `Vector3(...)` | `()`<br>`(const T&: x_value, const T&: y_value, const T&: z_value)` | — | All zero, or the given components |
| `zero` (static) | `()` | `Vector3` | The zero vector |
| `one` (static) | `()` | `Vector3` | Every component 1 |
| `filled` (static) | `(const T&: value)` | `Vector3` | Every component set to `value` |
| `unit_x` (static) | `()` | `Vector3` | (1, 0, …) |
| `unit_y` (static) | `()` | `Vector3` | (0, 1, …) |
| `unit_z` (static) | `()` | `Vector3` | (0, 0, 1, …) |
| `size` (static) | `()` | `unsigned long int` | How many components |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i`, checked |
| `operator+` | `(const Vector3&: o)` | `Vector3` | The sum |
| `operator-` | `(const Vector3&: o)`<br>`()` | `Vector3` | The difference, or the negation |
| `operator*` | `(const Vector3&: o)`<br>`(const T&: k)` | `Vector3` | Scaled by a number, or component by component |
| `operator/` | `(const Vector3&: o)`<br>`(const T&: k)` | `Vector3` | Divided by a number, or component by component |
| `operator+=` | `(const Vector3&: o)` | `Vector3&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Vector3&: o)` | `Vector3&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Vector3&: o)`<br>`(const T&: k)` | `Vector3&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const Vector3&: o)`<br>`(const T&: k)` | `Vector3&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Vector3&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Vector3&: o)` | `bool` | True when the two differ |
| `dot` | `(const Vector3&: o)` | `T` | The dot product |
| `length_squared` | `()` | `T` | The length squared, without a square root |
| `length` | `()` | `T` | The length |
| `magnitude` | `()` | `T` | The length |
| `normalized` | `()` | `Vector3` | The same direction with length 1 |
| `normalize` | `()` | `Vector3&` | Scales it to length 1 in place |
| `is_normalized` | `()` | `bool` | Whether its length is 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `distance` | `(const Vector3&: o)` | `T` | The distance to `o` |
| `distance_squared` | `(const Vector3&: o)` | `T` | The distance squared |
| `lerp` | `(const Vector3&: o, const T&: t)` | `Vector3` | Part way to `o`, `t` from 0 to 1 |
| `angle_to` | `(const Vector3&: o)` | `T` | The angle to `o` in radians |
| `project_onto` | `(const Vector3&: o)` | `Vector3` | Its projection onto `o` |
| `reject_from` | `(const Vector3&: o)` | `Vector3` | The part at right angles to `o` |
| `reflect` | `(const Vector3&: normal)` | `Vector3` | Reflected off a surface with that normal |
| `min` | `(const Vector3&: o)` | `Vector3` | The smaller of each component |
| `max` | `(const Vector3&: o)` | `Vector3` | The larger of each component |
| `abs` | `()` | `Vector3` | Each component made positive |
| `clamp` | `(const Vector3&: lo, const Vector3&: hi)` | `Vector3` | Each component clamped between two vectors |
| `sum` | `()` | `T` | The components added |
| `product` | `()` | `T` | The components multiplied |
| `min_component` | `()` | `T` | The smallest component |
| `max_component` | `()` | `T` | The largest component |
| `approx_equal` | `(const Vector3&: o, const T&: tolerance)`<br>`(const Vector3&: o)` | `bool` | Whether every component is within a tolerance |
| `to_vector` | `()` | `VectorN<T, 3>` | The components as a `Vector` |
| `to_dyn` | `()` | `DynVector<T>` | As a `DynVector` |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |
| `cross` | `(const Vector3&: o)` | `Vector3` | The cross product (3D and 7D) |
| `triple` | `(const Vector3&: b, const Vector3&: c)` | `T` | The scalar triple product with `b` and `c` |
| `xy` | `()` | `Vector2<T>` | The x and y components |
| `extend` | `(const T&: w_value)` | `Vector4<T>` | A `Vector4` with this and `w` |
| `rotated` | `(const Vector3&: axis, const T&: radians)` | `Vector3` | Turned about an axis by radians |
| `any_perpendicular` | `()` | `Vector3` | Some vector at right angles to it |

### `std::linalg::Vector4<T>` (struct)

A 4D vector.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `x` (field) | | `T` | The x component |
| `y` (field) | | `T` | The y component |
| `z` (field) | | `T` | The z component |
| `w` (field) | | `T` | The w component |
| `Vector4(...)` | `()`<br>`(const T&: x_value, const T&: y_value, const T&: z_value, const T&: w_value)` | — | All zero, or the given components |
| `zero` (static) | `()` | `Vector4` | The zero vector |
| `one` (static) | `()` | `Vector4` | Every component 1 |
| `filled` (static) | `(const T&: value)` | `Vector4` | Every component set to `value` |
| `unit_x` (static) | `()` | `Vector4` | (1, 0, …) |
| `unit_y` (static) | `()` | `Vector4` | (0, 1, …) |
| `unit_z` (static) | `()` | `Vector4` | (0, 0, 1, …) |
| `unit_w` (static) | `()` | `Vector4` | (0, 0, 0, 1) |
| `size` (static) | `()` | `unsigned long int` | How many components |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i`, checked |
| `operator+` | `(const Vector4&: o)` | `Vector4` | The sum |
| `operator-` | `(const Vector4&: o)`<br>`()` | `Vector4` | The difference, or the negation |
| `operator*` | `(const Vector4&: o)`<br>`(const T&: k)` | `Vector4` | Scaled by a number, or component by component |
| `operator/` | `(const Vector4&: o)`<br>`(const T&: k)` | `Vector4` | Divided by a number, or component by component |
| `operator+=` | `(const Vector4&: o)` | `Vector4&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Vector4&: o)` | `Vector4&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Vector4&: o)`<br>`(const T&: k)` | `Vector4&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const Vector4&: o)`<br>`(const T&: k)` | `Vector4&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Vector4&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Vector4&: o)` | `bool` | True when the two differ |
| `dot` | `(const Vector4&: o)` | `T` | The dot product |
| `length_squared` | `()` | `T` | The length squared, without a square root |
| `length` | `()` | `T` | The length |
| `magnitude` | `()` | `T` | The length |
| `normalized` | `()` | `Vector4` | The same direction with length 1 |
| `normalize` | `()` | `Vector4&` | Scales it to length 1 in place |
| `is_normalized` | `()` | `bool` | Whether its length is 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `distance` | `(const Vector4&: o)` | `T` | The distance to `o` |
| `distance_squared` | `(const Vector4&: o)` | `T` | The distance squared |
| `lerp` | `(const Vector4&: o, const T&: t)` | `Vector4` | Part way to `o`, `t` from 0 to 1 |
| `angle_to` | `(const Vector4&: o)` | `T` | The angle to `o` in radians |
| `project_onto` | `(const Vector4&: o)` | `Vector4` | Its projection onto `o` |
| `reject_from` | `(const Vector4&: o)` | `Vector4` | The part at right angles to `o` |
| `reflect` | `(const Vector4&: normal)` | `Vector4` | Reflected off a surface with that normal |
| `min` | `(const Vector4&: o)` | `Vector4` | The smaller of each component |
| `max` | `(const Vector4&: o)` | `Vector4` | The larger of each component |
| `abs` | `()` | `Vector4` | Each component made positive |
| `clamp` | `(const Vector4&: lo, const Vector4&: hi)` | `Vector4` | Each component clamped between two vectors |
| `sum` | `()` | `T` | The components added |
| `product` | `()` | `T` | The components multiplied |
| `min_component` | `()` | `T` | The smallest component |
| `max_component` | `()` | `T` | The largest component |
| `approx_equal` | `(const Vector4&: o, const T&: tolerance)`<br>`(const Vector4&: o)` | `bool` | Whether every component is within a tolerance |
| `to_vector` | `()` | `VectorN<T, 4>` | The components as a `Vector` |
| `to_dyn` | `()` | `DynVector<T>` | As a `DynVector` |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |
| `xyz` | `()` | `Vector3<T>` | The first three components |
| `xy` | `()` | `Vector2<T>` | The first two components |
| `project` | `()` | `Vector3<T>` | x, y and z divided by w |

### `std::linalg::VectorN<T, N>` (struct)

A vector of fixed size `N`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `data` (field) | | `array[N] T` | The components |
| `VectorN(...)` | `()`<br>`(const array[N] T&: values)`<br>`(Ts...: values)` | — | All zero, or the given components |
| `zero` (static) | `()` | `VectorN` | The zero vector |
| `filled` (static) | `(const T&: value)` | `VectorN` | Every component set to `value` |
| `one` (static) | `()` | `VectorN` | Every component 1 |
| `unit` (static) | `(unsigned long int: axis)` | `VectorN` | The unit vector along axis `i` |
| `size` (static) | `()` | `unsigned long int` | How many components |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i`, checked |
| `operator+` | `(const VectorN&: o)` | `VectorN` | The sum |
| `operator-` | `(const VectorN&: o)`<br>`()` | `VectorN` | The difference, or the negation |
| `operator*` | `(const VectorN&: o)`<br>`(const T&: k)` | `VectorN` | Scaled by a number, or component by component |
| `operator/` | `(const VectorN&: o)`<br>`(const T&: k)` | `VectorN` | Divided by a number, or component by component |
| `operator+=` | `(const VectorN&: o)` | `VectorN&` | `a += b` is `a = a + b` |
| `operator-=` | `(const VectorN&: o)` | `VectorN&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const VectorN&: o)`<br>`(const T&: k)` | `VectorN&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const VectorN&: o)`<br>`(const T&: k)` | `VectorN&` | `a /= b` is `a = a / b` |
| `operator==` | `(const VectorN&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const VectorN&: o)` | `bool` | True when the two differ |
| `dot` | `(const VectorN&: o)` | `T` | The dot product |
| `length_squared` | `()` | `T` | The length squared, without a square root |
| `length` | `()` | `T` | The length |
| `magnitude` | `()` | `T` | The length |
| `norm` | `()` | `T` | The Euclidean norm |
| `norm_1` | `()` | `T` | The sum of absolute values |
| `norm_inf` | `()` | `T` | The largest absolute value |
| `norm_p` | `(const T&: p)` | `T` | The p-norm |
| `normalized` | `()` | `VectorN` | The same direction with length 1 |
| `normalize` | `()` | `VectorN&` | Scales it to length 1 in place |
| `is_normalized` | `()` | `bool` | Whether its length is 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `distance` | `(const VectorN&: o)` | `T` | The distance to `o` |
| `distance_squared` | `(const VectorN&: o)` | `T` | The distance squared |
| `lerp` | `(const VectorN&: o, const T&: t)` | `VectorN` | Part way to `o`, `t` from 0 to 1 |
| `angle_to` | `(const VectorN&: o)` | `T` | The angle to `o` in radians |
| `project_onto` | `(const VectorN&: o)` | `VectorN` | Its projection onto `o` |
| `reject_from` | `(const VectorN&: o)` | `VectorN` | The part at right angles to `o` |
| `reflect` | `(const VectorN&: normal)` | `VectorN` | Reflected off a surface with that normal |
| `min` | `(const VectorN&: o)` | `VectorN` | The smaller of each component |
| `max` | `(const VectorN&: o)` | `VectorN` | The larger of each component |
| `abs` | `()` | `VectorN` | Each component made positive |
| `clamp` | `(const VectorN&: lo, const VectorN&: hi)` | `VectorN` | Each component clamped between two vectors |
| `sum` | `()` | `T` | The components added |
| `product` | `()` | `T` | The components multiplied |
| `mean` | `()` | `T` | The average component |
| `min_component` | `()` | `T` | The smallest component |
| `max_component` | `()` | `T` | The largest component |
| `argmin` | `()` | `unsigned long int` | The index of the smallest component |
| `argmax` | `()` | `unsigned long int` | The index of the largest component |
| `approx_equal` | `(const VectorN&: o, const T&: tolerance)`<br>`(const VectorN&: o)` | `bool` | Whether every component is within a tolerance |
| `to_dyn` | `()` | `DynVector<T>` | As a `DynVector` |
| `from_dyn` (static) | `(const DynVector<T>&: v)` | `VectorN` | From a `DynVector` |
| `outer` | `(const VectorN&: o)` | `Matrix<T, N, N>` | The outer product, a matrix |
| `cross` | `(const VectorN&: o)` | `VectorN` | The cross product (3D and 7D) |
| `begin` | `()` | `T*`<br>`const T*` | The first component, for `for` loops |
| `end` | `()` | `T*`<br>`const T*` | Just past the last component |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |

### `std::linalg::DynVector<T>` (class)

A vector whose size is chosen while the program runs.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `DynVector(...)` | `()`<br>`(unsigned long int: count)`<br>`(unsigned long int: count, const T&: value)`<br>`(const std::collections::Vector<T>&: values)` | — | All zero, or the given components |
| `zero` (static) | `(unsigned long int: count)` | `DynVector` | The zero vector |
| `filled` (static) | `(unsigned long int: count, const T&: value)` | `DynVector` | Every component set to `value` |
| `one` (static) | `(unsigned long int: count)` | `DynVector` | Every component 1 |
| `unit` (static) | `(unsigned long int: count, unsigned long int: axis)` | `DynVector` | The unit vector along axis `i` |
| `of` (static) | `(const std::collections::Vector<T>&: values)` | `DynVector` | A vector of these values |
| `size` | `()` | `unsigned long int` | How many components |
| `empty` | `()` | `bool` | Whether it has no components |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `push_back` | `(const T&: value)` | `void` | Adds a component |
| `resize` | `(unsigned long int: count)` | `void` | Changes the size |
| `values` | `()` | `const std::collections::Vector<T>&` | The components |
| `to_collection` | `()` | `std::collections::Vector<T>` | The components as a `Vector` |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i`, checked |
| `operator+` | `(const DynVector&: o)` | `DynVector` | The sum |
| `operator-` | `(const DynVector&: o)`<br>`()` | `DynVector` | The difference, or the negation |
| `operator*` | `(const DynVector&: o)`<br>`(const T&: k)` | `DynVector` | Scaled by a number, or component by component |
| `operator/` | `(const DynVector&: o)`<br>`(const T&: k)` | `DynVector` | Divided by a number, or component by component |
| `operator+=` | `(const DynVector&: o)` | `DynVector&` | `a += b` is `a = a + b` |
| `operator-=` | `(const DynVector&: o)` | `DynVector&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const DynVector&: o)`<br>`(const T&: k)` | `DynVector&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const DynVector&: o)`<br>`(const T&: k)` | `DynVector&` | `a /= b` is `a = a / b` |
| `operator==` | `(const DynVector&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const DynVector&: o)` | `bool` | True when the two differ |
| `dot` | `(const DynVector&: o)` | `T` | The dot product |
| `length_squared` | `()` | `T` | The length squared, without a square root |
| `length` | `()` | `T` | The length |
| `magnitude` | `()` | `T` | The length |
| `norm` | `()` | `T` | The Euclidean norm |
| `norm_1` | `()` | `T` | The sum of absolute values |
| `norm_inf` | `()` | `T` | The largest absolute value |
| `norm_p` | `(const T&: p)` | `T` | The p-norm |
| `normalized` | `()` | `DynVector` | The same direction with length 1 |
| `normalize` | `()` | `DynVector&` | Scales it to length 1 in place |
| `is_normalized` | `()` | `bool` | Whether its length is 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `distance` | `(const DynVector&: o)` | `T` | The distance to `o` |
| `distance_squared` | `(const DynVector&: o)` | `T` | The distance squared |
| `lerp` | `(const DynVector&: o, const T&: t)` | `DynVector` | Part way to `o`, `t` from 0 to 1 |
| `angle_to` | `(const DynVector&: o)` | `T` | The angle to `o` in radians |
| `project_onto` | `(const DynVector&: o)` | `DynVector` | Its projection onto `o` |
| `reject_from` | `(const DynVector&: o)` | `DynVector` | The part at right angles to `o` |
| `reflect` | `(const DynVector&: normal)` | `DynVector` | Reflected off a surface with that normal |
| `min` | `(const DynVector&: o)` | `DynVector` | The smaller of each component |
| `max` | `(const DynVector&: o)` | `DynVector` | The larger of each component |
| `abs` | `()` | `DynVector` | Each component made positive |
| `clamp` | `(const DynVector&: lo, const DynVector&: hi)` | `DynVector` | Each component clamped between two vectors |
| `sum` | `()` | `T` | The components added |
| `product` | `()` | `T` | The components multiplied |
| `mean` | `()` | `T` | The average component |
| `min_component` | `()` | `T` | The smallest component |
| `max_component` | `()` | `T` | The largest component |
| `argmin` | `()` | `unsigned long int` | The index of the smallest component |
| `argmax` | `()` | `unsigned long int` | The index of the largest component |
| `approx_equal` | `(const DynVector&: o, const T&: tolerance)`<br>`(const DynVector&: o)` | `bool` | Whether every component is within a tolerance |
| `outer` | `(const DynVector&: o)` | `DynMatrix<T>` | The outer product, a matrix |
| `cross` | `(const DynVector&: o)` | `DynVector` | The cross product (3D and 7D) |
| `begin` | `()` | `T*`<br>`const T*` | The first component, for `for` loops |
| `end` | `()` | `T*`<br>`const T*` | Just past the last component |
| `to_string` | `()` | `string` | Text such as `(1, 2, 3)` |

### `std::linalg::Matrix<T, R, C>` (struct)

An `R` × `C` matrix of fixed size.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `cells` (field) | | `array[R * C] T` | The elements, row by row |
| `Matrix(...)` | `()`<br>`(const array[R * C] T&: values)`<br>`(Ts...: values)` | — | All zero, or from values |
| `zero` (static) | `()` | `Matrix` | All zero |
| `filled` (static) | `(const T&: value)` | `Matrix` | Every element set to `value` |
| `identity` (static) | `()` | `Matrix` | The identity matrix |
| `diagonal` (static) | `(const VectorN<T, R>&: values)` | `Matrix` | A diagonal matrix from values |
| `from_rows` (static) | `(const array[R] VectorN<T, C>&: rows)` | `Matrix` | A matrix from rows |
| `from_columns` (static) | `(const array[C] VectorN<T, R>&: columns)` | `Matrix` | A matrix from columns |
| `from_dyn` (static) | `(const DynMatrix<T>&: m)` | `Matrix` | From a `DynMatrix` |
| `rows` (static) | `()` | `unsigned long int` | How many rows |
| `cols` (static) | `()` | `unsigned long int` | How many columns |
| `size` (static) | `()` | `unsigned long int` | How many elements |
| `is_square` (static) | `()` | `bool` | Whether rows equal columns |
| `operator()` | `(unsigned long int: r, unsigned long int: c)` | `T&`<br>`const T&` | The element at a row and column |
| `at` | `(unsigned long int: r, unsigned long int: c)` | `T&`<br>`const T&` | The element at a row and column, checked |
| `row` | `(unsigned long int: r)` | `VectorN<T, C>` | A row |
| `column` | `(unsigned long int: c)` | `VectorN<T, R>` | A column |
| `set_row` | `(unsigned long int: r, const VectorN<T, C>&: values)` | `void` | Replaces a row |
| `set_column` | `(unsigned long int: c, const VectorN<T, R>&: values)` | `void` | Replaces a column |
| `swap_rows` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two rows |
| `swap_columns` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two columns |
| `operator+` | `(const Matrix&: o)` | `Matrix` | The sum |
| `operator-` | `(const Matrix&: o)`<br>`()` | `Matrix` | The difference, or the negation |
| `operator*` | `(const T&: k)`<br>`(const Matrix<T, C, K>&: o)`<br>`(const VectorN<T, C>&: v)` | `Matrix`<br>`Matrix<T, R, K>`<br>`VectorN<T, R>` | The matrix product, or scaled by a number, or times a vector |
| `operator/` | `(const T&: k)` | `Matrix` | Divided by a number |
| `operator+=` | `(const Matrix&: o)` | `Matrix&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Matrix&: o)` | `Matrix&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const T&: k)`<br>`(const Matrix&: o)` | `Matrix&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const T&: k)` | `Matrix&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Matrix&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Matrix&: o)` | `bool` | True when the two differ |
| `hadamard` | `(const Matrix&: o)` | `Matrix` | Element by element product |
| `transpose` | `()` | `Matrix<T, C, R>` | Rows and columns swapped |
| `trace` | `()` | `T` | The sum of the diagonal |
| `to_dyn` | `()` | `DynMatrix<T>` | As a `DynMatrix` |
| `determinant` | `()` | `T` | The determinant |
| `inverse` | `()` | `Matrix` | The inverse. Throws a `linalg_error` when singular |
| `is_invertible` | `()` | `bool` | Whether it has an inverse |
| `is_singular` | `()` | `bool` | Whether it has no inverse |
| `rank` | `()` | `unsigned long int` | The rank |
| `solve` | `(const VectorN<T, R>&: b)` | `VectorN<T, C>` | x with m·x = b |
| `least_squares` | `(const VectorN<T, R>&: b)` | `VectorN<T, C>` | The x that makes m·x closest to b |
| `power` | `(long int: n)` | `Matrix` | Multiplied by itself `n` times; negative uses the inverse |
| `minor` | `(unsigned long int: r, unsigned long int: c)` | `T` | The minor at a row and column |
| `cofactor` | `(unsigned long int: r, unsigned long int: c)` | `T` | The cofactor at a row and column |
| `adjugate` | `()` | `Matrix` | The adjugate |
| `lu` | `()` | `LUDecomposition<T>` | The LU decomposition with partial pivoting |
| `qr` | `()` | `QRDecomposition<T>` | The QR decomposition |
| `cholesky` | `()` | `Matrix` | The Cholesky factor of a symmetric positive definite matrix |
| `svd` | `()` | `SingularValueDecomposition<T>` | The singular value decomposition |
| `singular_values` | `()` | `DynVector<T>` | The singular values |
| `condition_number` | `()` | `T` | The ratio of largest to smallest singular value |
| `pseudo_inverse` | `()` | `Matrix<T, C, R>` | The Moore–Penrose pseudo-inverse |
| `symmetric_eigen` | `()` | `SymmetricEigen<T>` | Eigenvalues and eigenvectors of a symmetric matrix |
| `eigenvalues` | `()` | `std::collections::Vector<std::math::Complex<T>>` | The eigenvalues, as complex numbers |
| `real_eigenvalues` | `()` | `DynVector<T>` | The real eigenvalues |
| `eigenvector` | `(const T&: value)` | `VectorN<T, R>` | An eigenvector for an eigenvalue |
| `eigenvectors` | `()` | `DynMatrix<T>` | The eigenvectors |
| `max_abs` | `()` | `T` | The largest absolute element |
| `frobenius_norm` | `()` | `T` | The square root of the sum of squares |
| `norm` | `()` | `T` | The Frobenius norm |
| `norm_1` | `()` | `T` | The largest column sum |
| `norm_inf` | `()` | `T` | The largest row sum |
| `norm_2` | `()` | `T` | The largest singular value |
| `approx_equal` | `(const Matrix&: o, const T&: tolerance)`<br>`(const Matrix&: o)` | `bool` | Whether every element is within a tolerance |
| `is_symmetric` | `()` | `bool` | Whether it equals its transpose |
| `is_diagonal` | `()` | `bool` | Whether only the diagonal is nonzero |
| `is_identity` | `()` | `bool` | Whether it's the identity |
| `is_upper_triangular` | `()` | `bool` | Whether everything below the diagonal is 0 |
| `is_lower_triangular` | `()` | `bool` | Whether everything above the diagonal is 0 |
| `is_orthogonal` | `()` | `bool` | Whether its transpose is its inverse |
| `is_positive_definite` | `()` | `bool` | Whether it's symmetric positive definite |
| `to_string` | `()` | `string` | The matrix as text, row by row |

### `std::linalg::DynMatrix<T>` (class)

A matrix whose size is chosen while the program runs.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `DynMatrix(...)` | `()`<br>`(unsigned long int: rows, unsigned long int: cols)`<br>`(unsigned long int: rows, unsigned long int: cols, const T&: value)` | — | All zero, or from values |
| `zero` (static) | `(unsigned long int: rows, unsigned long int: cols)` | `DynMatrix` | All zero |
| `filled` (static) | `(unsigned long int: rows, unsigned long int: cols, const T&: value)` | `DynMatrix` | Every element set to `value` |
| `identity` (static) | `(unsigned long int: n)` | `DynMatrix` | The identity matrix |
| `diagonal` (static) | `(const DynVector<T>&: values)` | `DynMatrix` | A diagonal matrix from values |
| `from_rows` (static) | `(const std::collections::Vector<DynVector<T>>&: rows)` | `DynMatrix` | A matrix from rows |
| `from_columns` (static) | `(const std::collections::Vector<DynVector<T>>&: columns)` | `DynMatrix` | A matrix from columns |
| `from_values` (static) | `(unsigned long int: rows, unsigned long int: cols, const std::collections::Vector<T>&: values)` | `DynMatrix` | From values row by row |
| `rows` | `()` | `unsigned long int` | How many rows |
| `cols` | `()` | `unsigned long int` | How many columns |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it has no elements |
| `is_square` | `()` | `bool` | Whether rows equal columns |
| `operator()` | `(unsigned long int: r, unsigned long int: c)` | `T&`<br>`const T&` | The element at a row and column |
| `at` | `(unsigned long int: r, unsigned long int: c)` | `T&`<br>`const T&` | The element at a row and column, checked |
| `values` | `()` | `const std::collections::Vector<T>&` | Every element, row by row |
| `row` | `(unsigned long int: r)` | `DynVector<T>` | A row |
| `column` | `(unsigned long int: c)` | `DynVector<T>` | A column |
| `diagonal_values` | `()` | `DynVector<T>` | The diagonal |
| `set_row` | `(unsigned long int: r, const DynVector<T>&: values)` | `void` | Replaces a row |
| `set_column` | `(unsigned long int: c, const DynVector<T>&: values)` | `void` | Replaces a column |
| `swap_rows` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two rows |
| `swap_columns` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two columns |
| `submatrix` | `(unsigned long int: first_row, unsigned long int: first_col, unsigned long int: rows, unsigned long int: cols)` | `DynMatrix` | A block of rows and columns |
| `without` | `(unsigned long int: r, unsigned long int: c)` | `DynMatrix` | The matrix with a row and column taken out |
| `minor` | `(unsigned long int: r, unsigned long int: c)` | `T` | The minor at a row and column |
| `cofactor` | `(unsigned long int: r, unsigned long int: c)` | `T` | The cofactor at a row and column |
| `cofactor_matrix` | `()` | `DynMatrix` | Every cofactor |
| `adjugate` | `()` | `DynMatrix` | The adjugate |
| `operator+` | `(const DynMatrix&: o)` | `DynMatrix` | The sum |
| `operator-` | `(const DynMatrix&: o)`<br>`()` | `DynMatrix` | The difference, or the negation |
| `operator*` | `(const T&: k)`<br>`(const DynMatrix&: o)`<br>`(const DynVector<T>&: v)` | `DynMatrix`<br>`DynVector<T>` | The matrix product, or scaled by a number, or times a vector |
| `operator/` | `(const T&: k)` | `DynMatrix` | Divided by a number |
| `operator+=` | `(const DynMatrix&: o)` | `DynMatrix&` | `a += b` is `a = a + b` |
| `operator-=` | `(const DynMatrix&: o)` | `DynMatrix&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const DynMatrix&: o)`<br>`(const T&: k)` | `DynMatrix&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const T&: k)` | `DynMatrix&` | `a /= b` is `a = a / b` |
| `operator==` | `(const DynMatrix&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const DynMatrix&: o)` | `bool` | True when the two differ |
| `hadamard` | `(const DynMatrix&: o)` | `DynMatrix` | Element by element product |
| `kronecker` | `(const DynMatrix&: o)` | `DynMatrix` | The Kronecker product |
| `transpose` | `()` | `DynMatrix` | Rows and columns swapped |
| `trace` | `()` | `T` | The sum of the diagonal |
| `max_abs` | `()` | `T` | The largest absolute element |
| `frobenius_norm` | `()` | `T` | The square root of the sum of squares |
| `norm` | `()` | `T` | The Frobenius norm |
| `norm_1` | `()` | `T` | The largest column sum |
| `norm_inf` | `()` | `T` | The largest row sum |
| `norm_2` | `()` | `T` | The largest singular value |
| `approx_equal` | `(const DynMatrix&: o, const T&: tolerance)`<br>`(const DynMatrix&: o)` | `bool` | Whether every element is within a tolerance |
| `is_symmetric` | `(const T&: tolerance)`<br>`()` | `bool` | Whether it equals its transpose |
| `is_diagonal` | `()` | `bool` | Whether only the diagonal is nonzero |
| `is_identity` | `()` | `bool` | Whether it's the identity |
| `is_upper_triangular` | `()` | `bool` | Whether everything below the diagonal is 0 |
| `is_lower_triangular` | `()` | `bool` | Whether everything above the diagonal is 0 |
| `is_orthogonal` | `()` | `bool` | Whether its transpose is its inverse |
| `lu` | `()` | `LUDecomposition<T>` | The LU decomposition with partial pivoting |
| `determinant` | `()` | `T` | The determinant |
| `is_invertible` | `()` | `bool` | Whether it has an inverse |
| `is_singular` | `()` | `bool` | Whether it has no inverse |
| `inverse` | `()` | `DynMatrix` | The inverse. Throws a `linalg_error` when singular |
| `solve` | `(const DynVector<T>&: b)`<br>`(const DynMatrix&: b)` | `DynVector<T>`<br>`DynMatrix` | x with m·x = b |
| `least_squares` | `(const DynVector<T>&: b)` | `DynVector<T>` | The x that makes m·x closest to b |
| `rank` | `()` | `unsigned long int` | The rank |
| `row_echelon` | `()` | `DynMatrix` | The reduced row echelon form |
| `power` | `(long int: n)` | `DynMatrix` | Multiplied by itself `n` times; negative uses the inverse |
| `qr` | `()` | `QRDecomposition<T>` | The QR decomposition |
| `cholesky` | `()` | `DynMatrix` | The Cholesky factor of a symmetric positive definite matrix |
| `is_positive_definite` | `()` | `bool` | Whether it's symmetric positive definite |
| `symmetric_eigen` | `()` | `SymmetricEigen<T>` | Eigenvalues and eigenvectors of a symmetric matrix |
| `eigenvalues` | `()` | `std::collections::Vector<std::math::Complex<T>>` | The eigenvalues, as complex numbers |
| `real_eigenvalues` | `()` | `DynVector<T>` | The real eigenvalues |
| `eigenvector` | `(const T&: value)` | `DynVector<T>` | An eigenvector for an eigenvalue |
| `eigenvectors` | `()` | `DynMatrix` | The eigenvectors |
| `svd` | `()` | `SingularValueDecomposition<T>` | The singular value decomposition |
| `singular_values` | `()` | `DynVector<T>` | The singular values |
| `condition_number` | `()` | `T` | The ratio of largest to smallest singular value |
| `pseudo_inverse` | `()` | `DynMatrix` | The Moore–Penrose pseudo-inverse |
| `null_space` | `()` | `DynMatrix` | A matrix whose columns span the null space |
| `to_string` | `()` | `string` | The matrix as text, row by row |

### `std::linalg::KVector<T, K, N>` (struct)

A grade-`K` element of the exterior algebra of `N` dimensions, with C(N, K) components.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `data` (field) | | `array[detail::kv_components<N, K>] T` | The components |
| `KVector(...)` | `()`<br>`(const array[detail::kv_components<N, K>] T&: values)`<br>`(Ts...: values)` | — | All zero, or the given components |
| `zero` (static) | `()` | `KVector` | The zero k-vector |
| `unit` (static) | `(unsigned long int: component)` | `KVector` | The basis element for a set of axes |
| `from_vector` (static) | `(const VectorN<T, N>&: v)` | `KVector` | A 1-vector from a vector |
| `of_scalar` (static) | `(const T&: value)` | `KVector` | A 0-vector holding a number |
| `size` (static) | `()` | `unsigned long int` | How many components |
| `grade` (static) | `()` | `unsigned long int` | K |
| `dimension` (static) | `()` | `unsigned long int` | N |
| `indices_of` (static) | `(unsigned long int: component)` | `std::collections::Vector<unsigned long int>` | The axes of component `i` |
| `component_of` (static) | `(const std::collections::Vector<unsigned long int>&: indices)` | `unsigned long int` | The component for a set of axes |
| `operator[]` | `(unsigned long int: component)` | `T&`<br>`const T&` | Component `i` |
| `component` | `(unsigned long int: index)` | `T&`<br>`const T&` | The component for a set of axes |
| `at<Is>` | `(Is...: indices)` | `T&`<br>`const T&` | Component `i`, checked |
| `scalar` | `()` | `T` | A 0-vector's value |
| `operator+` | `(const KVector&: o)` | `KVector` | The sum |
| `operator-` | `(const KVector&: o)`<br>`()` | `KVector` | The difference, or the negation |
| `operator*` | `(const T&: k)` | `KVector` | Scaled by a number |
| `operator/` | `(const T&: k)` | `KVector` | Divided by a number |
| `operator+=` | `(const KVector&: o)` | `KVector&` | `a += b` is `a = a + b` |
| `operator-=` | `(const KVector&: o)` | `KVector&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const T&: k)` | `KVector&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const T&: k)` | `KVector&` | `a /= b` is `a = a / b` |
| `operator==` | `(const KVector&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const KVector&: o)` | `bool` | True when the two differ |
| `dot` | `(const KVector&: o)` | `T` | The dot product |
| `norm_squared` | `()` | `T` | The norm squared |
| `norm` | `()` | `T` | The Euclidean norm |
| `magnitude` | `()` | `T` | The norm |
| `normalized` | `()` | `KVector` | The same with norm 1 |
| `is_zero` | `()` | `bool` | Whether every component is 0 |
| `approx_equal` | `(const KVector&: o, const T&: tolerance)`<br>`(const KVector&: o)` | `bool` | Whether every component is within a tolerance |
| `wedge<J>` | `(const KVector<T, J, N>&: o)` | `KVector<T, K + J, N>` | The wedge product with another k-vector |
| `hodge` | `()` | `KVector<T, N - K, N>` | The Hodge dual |
| `to_vector` | `()` | `VectorN<T, N>` | A 1-vector as a vector |
| `to_string` | `()` | `string` | The components with their basis, such as `2e01 + 3e12` |

### `std::linalg::LUDecomposition<T>` (struct)

A matrix split into lower and upper triangles with a row permutation.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `lower` (field) | | `DynMatrix<T>` | L, with ones on the diagonal |
| `upper` (field) | | `DynMatrix<T>` | U |
| `permutation` (field) | | `std::collections::Vector<unsigned long int>` | The row order |
| `sign` (field) | | `int` | +1 or −1, the permutation's sign |
| `singular` (field) | | `bool` | Whether the matrix was singular |
| `determinant` | `()` | `T` | The determinant |
| `solve` | `(const DynVector<T>&: b)`<br>`(const DynMatrix<T>&: b)` | `DynVector<T>`<br>`DynMatrix<T>` | x with m·x = b |
| `inverse` | `()` | `DynMatrix<T>` | The inverse |
| `permutation_matrix` | `()` | `DynMatrix<T>` | The permutation as a matrix |

### `std::linalg::QRDecomposition<T>` (struct)

A matrix split into an orthogonal Q and an upper triangle R.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `q` (field) | | `DynMatrix<T>` | The orthogonal factor |
| `r` (field) | | `DynMatrix<T>` | The upper triangular factor |

### `std::linalg::SymmetricEigen<T>` (struct)

The eigenvalues and eigenvectors of a symmetric matrix.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `values` (field) | | `DynVector<T>` | The eigenvalues, smallest first |
| `vectors` (field) | | `DynMatrix<T>` | The eigenvectors as columns |
| `vector` | `(unsigned long int: index)` | `DynVector<T>` | Eigenvector `i` |

### `std::linalg::SingularValueDecomposition<T>` (struct)

A matrix split into U, the singular values and V.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `u` (field) | | `DynMatrix<T>` | The left singular vectors |
| `singular_values` (field) | | `DynVector<T>` | The singular values, largest first |
| `v` (field) | | `DynMatrix<T>` | The right singular vectors |

### `std::linalg::AxisAngle<T>` (struct)

A rotation as an axis and an angle.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `axis` (field) | | `Vector3<T>` | The axis |
| `angle` (field) | | `T` | The angle in radians |

### `std::linalg::Quaternion<T>` (struct)

A quaternion, mostly for 3D rotations.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `w` (field) | | `T` | The real part |
| `x` (field) | | `T` | The i part |
| `y` (field) | | `T` | The j part |
| `z` (field) | | `T` | The k part |
| `Quaternion(...)` | `()`<br>`(const T&: w_value, const T&: x_value, const T&: y_value, const T&: z_value)`<br>`(const T&: scalar, const Vector3<T>&: vector)` | — | The given parts |
| `identity` (static) | `()` | `Quaternion` | No rotation |
| `zero` (static) | `()` | `Quaternion` | All zero |
| `from_axis_angle` (static) | `(const Vector3<T>&: axis, const T&: radians)` | `Quaternion` | A rotation about an axis by radians |
| `from_euler` (static) | `(const T&: roll, const T&: pitch, const T&: yaw)`<br>`(const Vector3<T>&: angles)` | `Quaternion` | A rotation from Euler angles in radians |
| `from_matrix` (static) | `(const Matrix<T, 3, 3>&: m)` | `Quaternion` | A rotation from a rotation matrix |
| `from_to` (static) | `(const Vector3<T>&: start, const Vector3<T>&: finish)` | `Quaternion` | The rotation that turns one direction into another |
| `look_rotation` (static) | `(const Vector3<T>&: forward, const Vector3<T>&: up)` | `Quaternion` | The rotation that faces a direction with an up vector |
| `operator+` | `(const Quaternion&: o)` | `Quaternion` | The sum |
| `operator-` | `(const Quaternion&: o)`<br>`()` | `Quaternion` | The difference, or the negation |
| `operator*` | `(const Quaternion&: o)`<br>`(const T&: k)`<br>`(const Vector3<T>&: v)` | `Quaternion`<br>`Vector3<T>` | The Hamilton product, or scaled, or a vector rotated |
| `operator/` | `(const T&: k)`<br>`(const Quaternion&: o)` | `Quaternion` | Divided by a number or quaternion |
| `operator+=` | `(const Quaternion&: o)` | `Quaternion&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Quaternion&: o)` | `Quaternion&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Quaternion&: o)`<br>`(const T&: k)` | `Quaternion&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const T&: k)` | `Quaternion&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Quaternion&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Quaternion&: o)` | `bool` | True when the two differ |
| `scalar_part` | `()` | `T` | w |
| `vector_part` | `()` | `Vector3<T>` | (x, y, z) |
| `dot` | `(const Quaternion&: o)` | `T` | The dot product |
| `norm_squared` | `()` | `T` | The norm squared |
| `norm` | `()` | `T` | The norm |
| `length` | `()` | `T` | The norm |
| `normalized` | `()` | `Quaternion` | Scaled to norm 1 |
| `normalize` | `()` | `Quaternion&` | Scales to norm 1 in place |
| `is_normalized` | `()` | `bool` | Whether its norm is 1 |
| `conjugate` | `()` | `Quaternion` | The vector part negated |
| `inverse` | `()` | `Quaternion` | The inverse |
| `rotate` | `(const Vector3<T>&: v)` | `Vector3<T>` | A vector turned by this rotation |
| `angle` | `()` | `T` | The rotation angle in radians |
| `axis` | `()` | `Vector3<T>` | The rotation axis |
| `to_axis_angle` | `()` | `AxisAngle<T>` | The rotation as an axis and angle |
| `to_euler` | `()` | `Vector3<T>` | The rotation as Euler angles |
| `to_matrix3` | `()` | `Matrix<T, 3, 3>` | The rotation as a 3×3 matrix |
| `to_matrix4` | `()` | `Matrix<T, 4, 4>` | The rotation as a 4×4 matrix |
| `exp` | `()` | `Quaternion` | The quaternion exponential |
| `log` | `()` | `Quaternion` | The quaternion logarithm |
| `pow` | `(const T&: power)` | `Quaternion` | To a power |
| `slerp` | `(const Quaternion&: o, const T&: t)` | `Quaternion` | Spherical interpolation to `o` |
| `nlerp` | `(const Quaternion&: o, const T&: t)` | `Quaternion` | Normalized linear interpolation to `o` |
| `angle_to` | `(const Quaternion&: o)` | `T` | The angle between two rotations |
| `approx_equal` | `(const Quaternion&: o, const T&: tolerance)`<br>`(const Quaternion&: o)` | `bool` | Whether every part is within a tolerance |
| `same_rotation` | `(const Quaternion&: o)` | `bool` | Whether two quaternions are the same rotation (q and −q are) |
| `to_vector` | `()` | `Vector4<T>` | The four parts as a `Vector4` |
| `to_string` | `()` | `string` | Text such as `1 + 2i + 3j + 4k` |

### `std::linalg::Octonion<T>` (struct)

An octonion: eight components with the Cayley–Dickson product.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `e` (field) | | `array[8] T` | The eight components |
| `Octonion(...)` | `()`<br>`(const array[8] T&: values)`<br>`(const T&: e0, const T&: e1, const T&: e2, const T&: e3, const T&: e4, const T&: e5, const T&: e6, const T&: e7)`<br>`(const Quaternion<T>&: a, const Quaternion<T>&: b)` | — | The given components |
| `zero` (static) | `()` | `Octonion` | All zero |
| `one` (static) | `()` | `Octonion` | The real unit |
| `unit` (static) | `(unsigned long int: index)` | `Octonion` | The basis element eᵢ |
| `real_value` (static) | `(const T&: value)` | `Octonion` | An octonion with only a real part |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Component `i` |
| `real` | `()` | `T` | The real part |
| `imaginary` | `()` | `VectorN<T, 7>` | The seven imaginary parts |
| `first_half` | `()` | `Quaternion<T>` | The first quaternion of the Cayley–Dickson pair |
| `second_half` | `()` | `Quaternion<T>` | The second quaternion |
| `operator+` | `(const Octonion&: o)` | `Octonion` | The sum |
| `operator-` | `(const Octonion&: o)`<br>`()` | `Octonion` | The difference, or the negation |
| `operator*` | `(const T&: k)`<br>`(const Octonion&: o)` | `Octonion` | The octonion product, which isn't associative, or scaled |
| `operator/` | `(const T&: k)`<br>`(const Octonion&: o)` | `Octonion` | Divided by a number or octonion |
| `operator+=` | `(const Octonion&: o)` | `Octonion&` | `a += b` is `a = a + b` |
| `operator-=` | `(const Octonion&: o)` | `Octonion&` | `a -= b` is `a = a - b` |
| `operator*=` | `(const Octonion&: o)`<br>`(const T&: k)` | `Octonion&` | `a *= b` is `a = a * b` |
| `operator/=` | `(const T&: k)` | `Octonion&` | `a /= b` is `a = a / b` |
| `operator==` | `(const Octonion&: o)` | `bool` | True when the two are equal |
| `operator!=` | `(const Octonion&: o)` | `bool` | True when the two differ |
| `conjugate` | `()` | `Octonion` | The imaginary parts negated |
| `dot` | `(const Octonion&: o)` | `T` | The dot product |
| `norm_squared` | `()` | `T` | The norm squared |
| `norm` | `()` | `T` | The norm |
| `normalized` | `()` | `Octonion` | Scaled to norm 1 |
| `inverse` | `()` | `Octonion` | The inverse |
| `approx_equal` | `(const Octonion&: o, const T&: tolerance)`<br>`(const Octonion&: o)` | `bool` | Whether every part is within a tolerance |
| `to_string` | `()` | `string` | The components as text |

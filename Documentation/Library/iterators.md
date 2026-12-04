# iterators

`iterators` has the iterator classes the library's containers use, a `Range` that holds a pair of iterators, Python-style helpers such as `range`, `enumerate` and `zip`, and functions that work on anything a `for` loop can walk through, written with [`iterable<T>`](../../documentation.md#iterable-parameters) instead of templates.

```walnut
import module.iterators
```

Everything is in the namespace `std::iterators`. `import module.collections` imports it too.

## Contents

1. [A first example](#a-first-example)
2. [Iterator classes](#iterator-classes)
3. [Going backwards](#going-backwards)
4. [Range](#range)
5. [Functions on iterables](#functions-on-iterables)
6. [Looping helpers](#looping-helpers)
7. [Using the iterators in your own containers](#using-the-iterators-in-your-own-containers)

## A first example

```walnut
import module.io
import module.collections
import module.iterators

function main() -> int {
    std::collections::DynamicArray<int>: scores = std::collections::DynamicArray<int>::of(7, 3, 9, 4);
    std::collections::LinkedList<string>: names = std::collections::LinkedList<string>("ann", "bob", "cy");

    for (int: s in scores.backwards()) {
        std::io::print(s, " ");
    }
    std::io::println("");

    std::io::println(std::iterators::count_if(scores, [](const int&: s) -> bool { return s > 5; }), " ",
                     std::iterators::max_of(scores), " ", std::iterators::min_of(names));
    return 0;
} end function main
```

This prints `4 9 3 7` and then `2 9 ann`.

## Iterator classes

Each class takes a `bool Reverse` template argument, `false` by default. With `true` it walks the other way: `++` goes backwards and `--` goes forwards. Every one has `==`, `!=`, prefix `++` and unary `*`, and a `value_type` alias for the element type `T`.

| Class | Walks over | `*it` gives |
|---|---|---|
| `Pointer<T, Reverse>` | Elements stored one after another, from a `T*` and an index | `base[index]` |
| `Indexed<C, T, Reverse>` | A container `C` with `operator([])`, from a `C*` and an index | `(*owner)[index]` |
| `Linked<N, T, Reverse>` | Nodes with `value`, `next` and `prev` fields | `node->value` |
| `Tree<N, T, Reverse>` | Nodes of a binary search tree with `left`, `right`, `parent` and `entry` fields, in order | `node->entry` |
| `Sparse<T, Reverse>` | An array of slots, skipping the ones whose flag in a parallel `const char*` array isn't the "filled" mark (`'f'` unless another is given) | `slots[index]` |
| `Keys<It, K>`, `Values<It, V>` | Another iterator over pairs | `(*inner).first`, `(*inner).second` |

`Pointer`, `Indexed`, `Linked` and `Tree` also have `--` and `operator(->)`. `Pointer` and `Indexed` have `position()`, the current index.

`Pointer`, `Indexed` and `Sparse` have static `first(...)` and `past(...)` functions that give the iterator at the first element and the one just past the last, for whichever direction `Reverse` picks, so the same code makes forward and backward ranges:

```walnut
using Back = std::iterators::Pointer<int, true>;
for (Back: it = Back::first(data, count); it != Back::past(data, count); ++it) {
    std::io::print(*it);
}
```

A `Pointer` going backwards keeps an index one past the element it reads, as C++'s `reverse_iterator` does: it starts at `count`, reads the element at `index - 1`, and stops at 0, so its index never goes negative. `position()` gives the element's own index.

## Going backwards

Every container in [collections](collections.md) has an `Iterator` and a `ReverseIterator`, made from these classes, plus:

| Method | Gives |
|---|---|
| `rbegin()`, `rend()` | `ReverseIterator`s at the last element and just before the first |
| `backwards()` | A `Range` of those two, so `for (T: x in c.backwards())` walks from the back |

`Vector`, `DynamicArray`, `SmallVector` and `Span` use `Pointer<T, true>` (`Pointer<const T, true>` on a `const` container), `LinkedList` uses `Linked`, `Deque` uses `Indexed`, `Map` and `Set` use `Tree`, `UnorderedMap` uses `Sparse`, and `UnorderedSet` uses `Keys` over its map's iterators. The array containers' existing `reversed()` still gives a reversed copy; `backwards()` copies nothing.

## Range

`Range<It>` holds two iterators, `first` and `last`, and has `begin()`, `end()` and `empty()`, so any pair of iterators can go in a `for` loop or be passed where an `iterable<T>` is wanted:

```walnut
std::iterators::Range<int*>: middle = std::iterators::Range<int*>(v.data() + 1, v.data() + 3);
```

## Functions on iterables

These take an `iterable<T>`: an array, a string, a generator, a container, a `Range`, or any class of yours with `begin()` and `end()`. `T` is the element type and is worked out from the argument.

| Function | Gives |
|---|---|
| `count(items)` | How many elements there are |
| `count_if(items, test)` | How many pass `test`, a `std::Predicate<T>` |
| `any_of(items, test)`, `all_of(...)`, `none_of(...)` | Whether some, every or no element passes `test` |
| `contains(items, value)` | Whether an element equals `value` |
| `index_of(items, value)`, `index_if(items, test)` | The position of the first match, or `std::npos` |
| `sum(items)` | The elements added up, starting from `T()` |
| `fold(items, start, step)` | `step(step(start, a), b)` and so on; `step` takes the running value and an element |
| `min_of(items)`, `max_of(items)`, each with an optional `std::Compare<T>` | The smallest or largest element; throws `std::errors::empty_range` when there are none |
| `each(items, act)` | Calls `act`, a `std::Action<T>`, on every element; `items` is an `iterable<T>&`, so `act` can change them |

## Looping helpers

These work like Python's `range`, `enumerate`, `zip` and `itertools`. Each one is a [generator](../../documentation.md#coroutines): it makes its values one at a time as a `for` loop asks for them, so nothing is copied into a new container, and helpers can be put inside each other.

```walnut
import module.collections
import module.iterators
import module.io

using namespace std::iterators;

function main() -> int {
    std::collections::Vector<string>: names{"ann", "bob", "cy"};
    array[] int: ages = {31, 25, 40, 99};

    for (auto: [i, name] in enumerate(names, 1)) {
        std::io::print(i, ".", name, " ");
    }
    for (auto: [name, age] in zip(names, ages)) {
        std::io::print(name, "=", age, " ");
    }
    std::io::println();

    for (long int: k in range(10, 0, -3)) {
        std::io::print(k, " ");
    }
    for (int: a in take(filter(ages, [](const int&: a) -> bool { return a > 30; }), 2)) {
        std::io::print(a, " ");
    }
    for (auto: [a, b] in pairwise(ages)) {
        std::io::print(b - a, " ");
    }
    std::io::println();
    return 0;
} end function main
```

This prints `1.ann 2.bob 3.cy ann=31 bob=25 cy=40` and then `10 7 4 1 31 40 -6 15 59`.

| Function | Gives, one at a time |
|---|---|
| `range(stop)`, `range(start, stop)`, `range(start, stop, step)` | The `long int`s from `start` (or `0`) up to but not including `stop`, `step` apart; a negative `step` counts down, and a `step` of `0` throws `std::errors::empty_range` |
| `enumerate(items)`, `enumerate(items, start)` | A `Numbered<T>` for each element, with fields `index` (an `unsigned long int`, from `start`, or `0`) and `value` |
| `zip(a, b)` | A `Zipped<A, B>` with fields `first` and `second`, pairing elements until either side runs out |
| `chain(a, b)` | The elements of `a`, then those of `b` |
| `take(items, n)`, `skip(items, n)` | The first `n` elements, or all but the first `n` |
| `take_while(items, test)`, `skip_while(items, test)` | Elements while `test` passes, or everything from the first one that fails it |
| `filter(items, test)` | The elements that pass `test`, a `std::Predicate<T>` |
| `map(items, change)` | `change(x)` for each element; the result type comes from `change` |
| `pairwise(items)` | Each element with the one after it, as a `Zipped<T, T>` |
| `running(items)` | Running totals: the first element, then the first two added, and so on |
| `repeat(value, times)` | `value`, `times` times |
| `cycle(items, times)` | All the elements, over again `times` times |

- `Numbered` and `Zipped` are structs, so `for (auto: [i, x] in enumerate(v))` and `for (auto: [a, b] in zip(x, y))` unpack them.
- The results are generators, which can be passed to anything that takes an `iterable<T>`, including the functions above and in [Functions on iterables](#functions-on-iterables): `count(filter(v, test))`, `sum(take(v, 3))`.
- A generator can be looped over once. To go through the values again, call the function again.
- The helpers keep a reference to containers and arrays they are given, as a `for` loop does, so pass a variable rather than a temporary container (`enumerate(make_list())` would use the list after it is gone). Generators, including the results of these helpers, are kept alive, so nesting them is always fine.
- `zip` reads all of `b` before giving its first pair, so `b` has to be a finite sequence.

## Using the iterators in your own containers

A container of yours can use these classes instead of writing its own iterator:

```walnut
template <typename T>
class Ring {
    T*: m_data = nullptr;
    long int: m_count = 0;
public:
    using Iterator = std::iterators::Pointer<T>;
    using ReverseIterator = std::iterators::Pointer<T, true>;

    function begin() const -> Iterator {
        return Iterator::first(m_data, m_count);
    } end function begin

    function end() const -> Iterator {
        return Iterator::past(m_data, m_count);
    } end function end

    function backwards() const -> std::iterators::Range<ReverseIterator> {
        return std::iterators::Range<ReverseIterator>(ReverseIterator::first(m_data, m_count), ReverseIterator::past(m_data, m_count));
    } end function backwards
} end class Ring
```

It then works in `for` loops, in the `std::iterators` functions and anywhere else an `iterable<T>` is taken.

## Reference

Every public name in `iterators`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::iterators`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `count<T>` | `(iterable<T>: items)` | `unsigned long int` | How many elements there are |
| `count_if<T>` | `(iterable<T>: items, std::Predicate<T>: keep)` | `unsigned long int` | How many elements pass `keep` |
| `any_of<T>` | `(iterable<T>: items, std::Predicate<T>: test)` | `bool` | Whether some element passes `test` |
| `all_of<T>` | `(iterable<T>: items, std::Predicate<T>: test)` | `bool` | Whether every element passes `test` |
| `none_of<T>` | `(iterable<T>: items, std::Predicate<T>: test)` | `bool` | Whether no element passes `test` |
| `contains<T>` | `(iterable<T>: items, const T&: value)` | `bool` | Whether an element equals `value` |
| `index_of<T>` | `(iterable<T>: items, const T&: value)` | `unsigned long int` | The position of the first element equal to `value`, or `std::npos` |
| `index_if<T>` | `(iterable<T>: items, std::Predicate<T>: test)` | `unsigned long int` | The position of the first element that passes `test`, or `std::npos` |
| `sum<T>` | `(iterable<T>: items)` | `T` | The elements added up, starting from `T()` |
| `fold<T, U>` | `(iterable<T>: items, U: start, function(const U&, const T&) -> U: step)` | `U` | `step(step(start, a), b)` and so on, through every element |
| `min_of<T>` | `(iterable<T>: items)`<br>`(iterable<T>: items, std::Compare<T>: less)` | `T` | The smallest element, optionally by `less`. Throws `empty_range` when there are none |
| `max_of<T>` | `(iterable<T>: items)`<br>`(iterable<T>: items, std::Compare<T>: less)` | `T` | The largest element, optionally by `less`. Throws `empty_range` when there are none |
| `each<T>` | `(iterable<T>&: items, std::Action<T>: act)` | `void` | Calls `act` on every element, which it may change |
| `range` | `(long int: start, long int: stop, long int: step)`<br>`(long int: start, long int: stop)`<br>`(long int: stop)` | `generator<long int>` | The `long int`s from `start` (or 0) up to but not including `stop`, `step` apart; a negative `step` counts down |
| `enumerate<T>` | `(iterable<T>: items, unsigned long int: start = 0)` | `generator<Numbered<T>>` | Each element with its position, as a `Numbered<T>`, counting from `start` |
| `zip<A, B>` | `(iterable<A>: a, iterable<B>: b)` | `generator<Zipped<A, B>>` | Pairs of elements from `a` and `b` as `Zipped<A, B>`, until either runs out |
| `chain<T>` | `(iterable<T>: a, iterable<T>: b)` | `generator<T>` | The elements of `a`, then those of `b` |
| `take<T>` | `(iterable<T>: items, unsigned long int: n)` | `generator<T>` | The first `n` elements |
| `skip<T>` | `(iterable<T>: items, unsigned long int: n)` | `generator<T>` | All but the first `n` elements |
| `take_while<T>` | `(iterable<T>: items, std::Predicate<T>: keep)` | `generator<T>` | Elements while `keep` passes |
| `skip_while<T>` | `(iterable<T>: items, std::Predicate<T>: drop)` | `generator<T>` | Everything from the first element that `drop` fails |
| `filter<T>` | `(iterable<T>: items, std::Predicate<T>: keep)` | `generator<T>` | The elements that pass `keep` |
| `map<T, R>` | `(iterable<T>: items, function(const T&) -> R: change)` | `generator<R>` | `change(x)` for each element |
| `pairwise<T>` | `(iterable<T>: items)` | `generator<Zipped<T, T>>` | Each element with the one after it, as a `Zipped<T, T>` |
| `repeat<T>` | `(const T&: value, unsigned long int: times)` | `generator<T>` | `value`, `times` times |
| `cycle<T>` | `(iterable<T>: items, unsigned long int: times)` | `generator<T>` | All the elements, over again `times` times |
| `running<T>` | `(iterable<T>: items)` | `generator<T>` | Running totals: the first element, then the first two added, and so on |

### `std::iterators::Pointer<T, Reverse>` (class)

An iterator over elements stored one after another, from a pointer and an index, forwards or (with `Reverse`) backwards.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `T` | The element type |
| `base` (field) | | `T*` | The first element |
| `index` (field) | | `unsigned long int` | The current index |
| `Pointer(...)` | `()`<br>`(T*: start, unsigned long int: at)` | — | An iterator at nothing, or at the given place |
| `operator==` | `(const Pointer&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Pointer&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Pointer&` | Steps to the next element |
| `operator--` | `()` | `Pointer&` | Steps to the previous element |
| `slot` | `()` | `unsigned long int` | The index of the current slot |
| `operator*` | `()` | `T&` | The element |
| `operator->` | `()` | `T*` | A pointer to the element |
| `position` | `()` | `unsigned long int` | How far from the start it is |
| `first` (static) | `(T*: start, unsigned long int: count)` | `Pointer` | An iterator at the first of `count` elements |
| `past` (static) | `(T*: start, unsigned long int: count)` | `Pointer` | An iterator just past the last of `count` elements |

### `std::iterators::Indexed<C, T, Reverse>` (class)

An iterator over a container with `operator([])`, from a pointer to it and an index.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `T` | The element type |
| `owner` (field) | | `C*` | The container |
| `index` (field) | | `unsigned long int` | The current index |
| `Indexed(...)` | `()`<br>`(C*: container, unsigned long int: at)` | — | An iterator at nothing, or at the given place |
| `operator==` | `(const Indexed&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Indexed&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Indexed&` | Steps to the next element |
| `operator--` | `()` | `Indexed&` | Steps to the previous element |
| `slot` | `()` | `unsigned long int` | The index of the current slot |
| `operator*` | `()` | `T&` | The element |
| `operator->` | `()` | `T*` | A pointer to the element |
| `position` | `()` | `unsigned long int` | How far from the start it is |
| `first` (static) | `(C*: container, unsigned long int: count)` | `Indexed` | An iterator at the container's first element |
| `past` (static) | `(C*: container, unsigned long int: count)` | `Indexed` | An iterator just past its last element |

### `std::iterators::Linked<N, T, Reverse>` (class)

An iterator over nodes with `value`, `next` and `prev` fields.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `T` | The element type |
| `node` (field) | | `N*` | The current node |
| `Linked(...)` | `()`<br>`(N*: at)` | — | An iterator at nothing, or at the given place |
| `operator==` | `(const Linked&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Linked&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Linked&` | Steps to the next element |
| `operator--` | `()` | `Linked&` | Steps to the previous element |
| `operator*` | `()` | `T&` | The element |
| `operator->` | `()` | `T*` | A pointer to the element |

### `std::iterators::Tree<N, T, Reverse>` (class)

An in-order iterator over binary search tree nodes with `left`, `right`, `parent` and `entry` fields.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `T` | The element type |
| `node` (field) | | `N*` | The current node |
| `Tree(...)` | `()`<br>`(N*: at)` | — | An iterator at nothing, or at the given place |
| `first` (static) | `(N*: root)` | `Tree` | An iterator at the smallest node under `root` |
| `past` (static) | `()` | `Tree` | An iterator past the largest node |
| `operator==` | `(const Tree&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Tree&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Tree&` | Steps to the next element |
| `operator--` | `()` | `Tree&` | Steps to the previous element |
| `operator*` | `()` | `T&` | The element |
| `operator->` | `()` | `T*` | A pointer to the element |

### `std::iterators::Sparse<T, Reverse>` (class)

An iterator over an array of slots that skips the ones whose flag isn't the "filled" mark.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `T` | The element type |
| `slots` (field) | | `T*` | The slots |
| `state` (field) | | `const char*` | The flags, one per slot |
| `capacity` (field) | | `unsigned long int` | How many slots |
| `index` (field) | | `unsigned long int` | The current slot |
| `filled` (field) | | `char` | The flag that marks a filled slot |
| `Sparse(...)` | `()`<br>`(T*: s, const char*: flags, unsigned long int: count, unsigned long int: at, char: mark = 'f')` | — | An iterator at nothing, or at the given place |
| `first` (static) | `(T*: s, const char*: flags, unsigned long int: count, char: mark = 'f')` | `Sparse` | An iterator at the first filled slot |
| `past` (static) | `(T*: s, const char*: flags, unsigned long int: count, char: mark = 'f')` | `Sparse` | An iterator past the last slot |
| `operator==` | `(const Sparse&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Sparse&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Sparse&` | Steps to the next element |
| `slot` | `()` | `unsigned long int` | The index of the current slot |
| `operator*` | `()` | `T&` | The element |
| `operator->` | `()` | `T*` | A pointer to the element |

### `std::iterators::Keys<It, K>` (class)

An iterator that gives the `first` of each pair another iterator gives.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `K` | The element type |
| `inner` (field) | | `It` | The iterator over pairs |
| `Keys(...)` | `()`<br>`(const It&: at)` | — | An iterator at nothing, or at the given place |
| `operator==` | `(const Keys&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Keys&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Keys&` | Steps to the next element |
| `operator*` | `()` | `K&` | The current pair's `first` |

### `std::iterators::Values<It, V>` (class)

An iterator that gives the `second` of each pair another iterator gives.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `value_type` (type) | | `V` | The element type |
| `inner` (field) | | `It` | The iterator over pairs |
| `Values(...)` | `()`<br>`(const It&: at)` | — | An iterator at nothing, or at the given place |
| `operator==` | `(const Values&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Values&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Values&` | Steps to the next element |
| `operator*` | `()` | `V&` | The current pair's `second` |

### `std::iterators::Range<It>` (class)

A pair of iterators that a `for` loop can walk, such as `c.backwards()`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `first` (field) | | `It` | The start |
| `last` (field) | | `It` | The end |
| `Range(...)` | `()`<br>`(const It&: a, const It&: b)` | — | An empty range, or the iterators `a` to `b` |
| `begin` | `()` | `It` | The start |
| `end` | `()` | `It` | The end |
| `empty` | `()` | `bool` | Whether the start is the end |

### `std::iterators::Numbered<T>` (struct)

An element with its position, from `enumerate`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `index` (field) | | `unsigned long int` | The position |
| `value` (field) | | `T` | The element |

### `std::iterators::Zipped<A, B>` (struct)

A pair of elements, from `zip` and `pairwise`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `first` (field) | | `A` | The element from the first sequence |
| `second` (field) | | `B` | The element from the second sequence |

### `std::errors::empty_range` (class)

Thrown by `min_of` and `max_of` on no elements, and by `range` with a `step` of 0.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `empty_range(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

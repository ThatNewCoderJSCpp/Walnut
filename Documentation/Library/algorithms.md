# algorithms

`algorithms` has searching, sorting and the other everyday operations on ranges of elements, in the style of C++'s `<algorithm>`. Each one takes a range as two iterators, `first` and `last`, where `last` is one past the end, so it works on any container whose `begin()` and `end()` give iterators: the [collections](collections.md), plain arrays through pointers, and your own classes.

```walnut
import module.algorithms
```

Everything is in the namespace `std::algorithms`. `import module.algorithms as alg` makes `alg::` a shorter name for it. The [collections](collections.md#searching-sorting-and-more) also have most of these as methods, such as `v.sort()` and `v.binary_search(x)`, and [strings](strings.md) have their own versions.

## Contents

1. [A first example](#a-first-example)
2. [Ranges and iterators](#ranges-and-iterators)
3. [Comparing and testing](#comparing-and-testing)
4. [Searching](#searching)
5. [Sorted ranges](#sorted-ranges)
6. [Sorting](#sorting)
7. [Changing a range](#changing-a-range)
8. [Copying, merging and sets](#copying-merging-and-sets)
9. [Counting and adding up](#counting-and-adding-up)
10. [Heaps](#heaps)
11. [Whole containers](#whole-containers)
12. [Your own containers](#your-own-containers)

## A first example

```walnut
import module.algorithms
import module.collections
import module.io

function main() -> int {
    std::collections::Vector<int>: v{5, 3, 9, 1, 7};
    std::algorithms::sort(v.begin(), v.end());
    bool: has = std::algorithms::binary_search(v.begin(), v.end(), 7);
    long int: at = std::algorithms::lower_bound(v.begin(), v.end(), 6) - v.begin();
    std::algorithms::sort(v.begin(), v.end(), [](int: a, int: b) -> bool { return a > b; });
    unsigned long int: odd = std::algorithms::count_if(v.begin(), v.end(), [](int: x) -> bool { return x % 2 == 1; });
    std::io::println(v[0], " ", has, " ", at, " ", odd);
    return 0;
} end function main
```

This prints `9 1 3 5`: after the second sort `v` is `9 7 5 3 1`, `7` was found, `6` belongs at position `3` of the ascending order, and all five numbers are odd.

## Ranges and iterators

- A range is `first, last`: every element from `first` up to, but not including, `last`. `v.begin(), v.end()` is all of `v`, and `v.begin() + 2, v.end()` skips the first two.
- Most functions only step forward with `++it`, so they work with any iterator, including those of `LinkedList`, `Deque`, `Map` and `Set`. The ones marked *random access* below jump around (`it + n`, `last - first`, `it[k]`), so they need pointers (from `Vector`, `DynamicArray`, `SmallVector`, `Span` or an array) or an iterator class with those operators.
- A function that finds a position gives back an iterator; `last` means "not found". Subtract `begin()` to get an index.
- Wherever a function compares elements, it uses `<` (or `==`). The overloads that take a `comp` use `comp(a, b)` instead, which must be `true` when `a` goes before `b`. A `pred` takes one element and gives a `bool`.
- `comp` is a [`std::Compare<E>`](core.md#function-types-and-comparators), `pred` a `std::Predicate<E>`, `key` a `std::Transform<E, K>` and `func` a `std::Action<E>`, where `E` is the element type, worked out from the lambda or function passed. Ready-made ones such as `std::less_than<int>`, `std::greater_than<int>` and `std::by<Person, int>(key)` fit too. A class object with an `operator(())` works when the call's other arguments already fix `E`; otherwise wrap it in a lambda.
- `distance(first, last)` gives the number of elements, `next(it, n)` and `prev(it, n)` move an iterator, and `iter_swap(a, b)` swaps two elements.

## Comparing and testing

| Function | Gives |
|---|---|
| `all_of(first, last, pred)`, `any_of(...)`, `none_of(...)` | Whether every, some or no element passes `pred` |
| `equal(first, last, other)`, `equal(first, last, o_first, o_last)` | Whether two ranges hold equal elements |
| `mismatch(first, last, o_first, o_last)` | The index of the first difference, or `std::npos` if the ranges are equal |
| `starts_with(first, last, p_first, p_last)`, `ends_with(...)` | Whether the range begins or ends with another one |
| `lexicographical_compare(first, last, o_first, o_last)` | Whether the first range comes before the second, like comparing words in a dictionary |
| `is_sorted(first, last)`, `is_sorted(first, last, comp)` | Whether the range is in order |
| `is_sorted_descending(first, last)` | Whether the range is in order from largest to smallest |
| `is_sorted_until(first, last)`, `is_sorted_until(first, last, comp)`, `is_sorted_until_descending(first, last)` | Where the order first breaks |
| `is_partitioned(first, last, pred)` | Whether every element passing `pred` comes before every one that doesn't |

## Searching

| Function | Gives |
|---|---|
| `find(first, last, value)`, `find_if(first, last, pred)`, `find_if_not(...)` | The first match |
| `find_last(first, last, value)`, `find_last_if(first, last, pred)` | The last match |
| `index_of(first, last, value)`, `index_if(first, last, pred)` | The index of the first match, or `std::npos` |
| `contains(first, last, value)`, `contains_if(first, last, pred)` | Whether there is a match |
| `adjacent_find(first, last)`, `adjacent_find(first, last, pred)` | The first of two equal neighbours |
| `find_first_of(first, last, s_first, s_last)` | The first element that is also in the second range |
| `search(first, last, s_first, s_last)` | Where the second range first appears inside the first |
| `search_n(first, last, n, value)` | Where `n` copies of `value` first appear in a row |
| `min_element(first, last)`, `max_element(...)`, each with an optional `comp` | The smallest or largest element |
| `minmax_element(first, last)` | Both, as a [`Range`](#copying-merging-and-sets) whose `first` is the smallest and `last` the largest |

## Sorted ranges

These are *random access*, and need the range to be sorted by the same order they search with.

| Function | Gives |
|---|---|
| `lower_bound(first, last, value)` | The first position where `value` could go without breaking the order |
| `upper_bound(first, last, value)` | The last such position |
| `equal_range(first, last, value)` | Both, as a `Range`; its size is how many elements equal `value` |
| `binary_search(first, last, value)` | Whether `value` is there |
| `binary_find(first, last, value)` | Where `value` is, or `last` |
| `exponential_search(first, last, value)` | The same as `binary_find`, faster when `value` is near the start |
| `fibonacci_search(first, last, value)` | The same as `binary_find`, using only additions to pick positions |
| `interpolation_search(first, last, value)` | The same for numbers, guessing positions from the values; very fast on evenly spread data |

Each also takes a `comp` as its last argument, except `interpolation_search`.

## Sorting

The sorts put the range in increasing order by `<`, and most take an optional `comp`. `sort`, `sort_unstable`, `auto_sort`, `stable_sort`, `sort_by`, `counting_sort` and `radix_sort` work on any iterator: when the range isn't a pointer range (from `Vector`, `DynamicArray`, `SmallVector`, `Span` or an array), they move the elements into a buffer, sort that and move them back. The others are *random access*.

| Function | How it sorts |
|---|---|
| `sort(first, last)`, `sort(first, last, comp)` | The usual choice. Stable: equal elements keep their order. Picks a method by element type (see [How sort chooses](#how-sort-chooses)) and finishes early on data that is already sorted or nearly sorted |
| `stable_sort(first, last)`, `stable_sort(first, last, comp)` | The same as `sort` |
| `sort_unstable(first, last)`, `sort_unstable(first, last, comp)`, `unstable_sort(...)` | Equal elements may change order. Never looks for existing order, so its speed is the same on every input: radix or counting sort for numbers, pattern-defeating quicksort otherwise |
| `auto_sort(first, last)`, `auto_sort(first, last, comp)` | The fastest choice. Looks for existing order first like `sort`, then falls back to `sort_unstable`, so equal elements may change order. `auto_sort(first, last, true)` sorts largest first |
| `sort_descending(first, last)`, `stable_sort_descending(first, last)` | From largest to smallest, stable |
| `sort_unstable_descending(first, last)`, `auto_sort_descending(first, last)` | From largest to smallest, unstable |
| `sort_by(first, last, key)`, `stable_sort_by(...)` | By `key(element)`, as in `sort_by(b, e, [](const Book&: b) -> string { return b.title; })`. `key` runs once per element, and equal keys keep their order |
| `sort_by_descending(first, last, key)`, `stable_sort_by_descending(...)` | By `key(element)`, largest first |
| `partial_sort(first, middle, last)` | Only the smallest `middle - first` elements, in order at the front |
| `nth_element(first, nth, last)` | Puts the element that belongs at `nth` there, with smaller ones before it and larger ones after |
| `intro_sort` | Introsort: quicksort that switches to heap sort if it goes badly, and insertion sort for short stretches |
| `merge_sort` | Top-down merge sort. Equal elements keep their order |
| `quick_sort`, `heap_sort`, `insertion_sort`, `shell_sort` | The named algorithm |
| `selection_sort`, `bubble_sort`, `cocktail_sort`, `gnome_sort` | The named algorithm. Slow on large ranges, but simple to follow |
| `counting_sort(first, last)`, `counting_sort(first, last, true)` | Integers or characters, by counting each value; fast when the values are close together. When they are spread too far apart it uses `radix_sort` instead. `true` sorts largest first |
| `radix_sort(first, last)` | Integers or characters of any width, digit by digit; fast on large ranges |

### How sort chooses

`sort`, `sort_unstable`, `auto_sort`, `stable_sort`, `sort_by` and the collection `sort()` methods run natively and pick a method from the element type and the number of elements:

| Elements | Method |
|---|---|
| Fewer than 24 | Insertion sort |
| `bool` | Counts the `true`s, in one pass |
| Hardware integers, `char` | Counting sort when the values are close together, otherwise radix sort from about 256 elements |
| `int` and narrower | Counting sort when the values are close together, otherwise radix sort from about 256 elements |
| `long int` | Radix sort from about 512 elements |
| `long long int` and wider integers | Pattern-defeating quicksort. Comparing these is cheaper than taking them apart digit by digit |
| Walnut floats, hardware floats | Radix sort from 512 to 1024 elements, depending on the width |
| Enums | Radix sort on the underlying value |
| Strings | Pattern-defeating quicksort |
| Anything else, or any sort with a `comp` | Pattern-defeating quicksort, or merge sort when the sort is stable |

**Stable or not.** For integers, characters, `bool` and enums, equal elements can't be told apart, so `sort` uses the same fast methods as `sort_unstable` and costs nothing extra. Stability only costs time for floats (where `0.0` and `-0.0` are equal), strings and your own types: there `sort` uses merge sort and `sort_unstable` uses pattern-defeating quicksort.

**Existing order.** `sort` and `auto_sort` (not `sort_unstable`) first walk the range looking for runs that are already in order, reversing runs that are strictly in the wrong order. They stop looking as soon as they find too many runs (about one per 128 elements, or 16 for numbers, where radix sort is already fast), so on random data the walk costs almost nothing. Then:

- one run: the range is sorted, and nothing else happens;
- a few runs: they are merged, skipping the parts of each run that are already in place;
- a long sorted front followed by unsorted elements, such as a sorted array with new elements added at the end: only the end is sorted, then merged into the front.

`auto_sort` also allows runs where equal elements sit in the wrong order, which `sort` can't reverse without breaking stability. On a `Vector`, `DynamicArray` or `SmallVector`, `auto_sort()` also returns at once when the container already knows it is sorted (see [Known order](collections.md#known-order)).

`sort_by` works out every key first, sorts the keys with the method above (radix sort for number keys, multikey quicksort for string keys), and then moves each element once. That makes it much faster than a `comp` that compares keys, especially when the elements are big records like books and the key is a string.

**Checking the order.** `is_sorted` and `is_sorted_until` on a pointer range run natively, in steps that stop as early as they can:

1. The first 64 pairs are checked one by one, which catches most unsorted data at once.
2. On ranges of 8192 elements or more, 32 pairs spread across the range are checked, so a range that is sorted at the start but not further on is caught without reading all of it. `is_sorted_until` then only reads up to the first bad pair it found.
3. Hardware numbers, `char`, enums and `bool` are checked in blocks of 256 pairs without branching, which the C++ compiler turns into SIMD instructions; each block is only searched pair by pair when it has a bad pair.
4. Ranges of about 2 million elements or more of built-in types (numbers, `char`, enums, `bool`, strings) are split between up to 8 threads, which stop as soon as one of them has an answer.
5. Everything else, and any check with a `comp`, goes pair by pair.

Other iterators go pair by pair.

**Special values.** `sort` and the other sorts without a `comp` put [special values](../../documentation.md#special-values) in one fixed order: `-inf`, then the finite numbers, then `inf`, then `nan`, `undefined` and `indeterminate`. Largest-first sorts reverse the first three groups and keep `nan`, `undefined` and `indeterminate` at the end. `is_sorted`, `is_sorted_until`, `lower_bound`, `upper_bound`, `binary_search` and the other sorted-range and heap functions use the same order when they have no `comp`, so they agree with `sort`.

```walnut
import module.algorithms

function main() -> int {
    array[6] int: raw = {4, 2, 6, 1, 5, 3};
    int*: start = &raw[0];
    std::algorithms::partial_sort(start, start + 3, start + 6);
    int: three = raw[0] + raw[1] + raw[2];
    std::algorithms::sort_descending(start, start + 6);
    int: top = raw[0];
    return 0;
} end function main
```

Here `three` is `6` (`1 + 2 + 3`) and `top` is `6`.

## Changing a range

| Function | Does |
|---|---|
| `fill(first, last, value)` | Sets every element to `value` |
| `iota(first, last, start)` | Sets the elements to `start`, `start + 1`, `start + 2` and so on |
| `generate(first, last, gen)` | Sets each element to `gen()` |
| `transform_in_place(first, last, op)` | Replaces each element `x` with `op(x)` |
| `replace(first, last, old_value, new_value)`, `replace_if(first, last, pred, new_value)` | Replaces matches; gives how many |
| `remove(first, last, value)`, `remove_if(first, last, pred)` | Moves the elements to keep to the front and gives the new end; the container still has to be shrunk, as the [collection methods](collections.md#searching-sorting-and-more) do for you |
| `unique(first, last)`, `unique(first, last, same)` | Removes repeats that are next to each other, the same way, and gives the new end |
| `reverse(first, last)` | Reverses the order |
| `rotate(first, middle, last)` | Moves `middle` to the front, keeping the order; gives where `first`'s element ended up |
| `rotate_left(first, last, n)`, `rotate_right(first, last, n)` | Rotates by `n` places (`1` if left out) |
| `shuffle(first, last)` | Puts the elements in a random order, using [`random`](random.md) |
| `partition(first, last, pred)`, `stable_partition(...)` | Moves the elements passing `pred` to the front and gives where they stop; the stable form keeps the order on both sides |
| `swap_ranges(first, last, other)` | Swaps the elements of two ranges |

## Copying, merging and sets

`out` is an iterator to write to, with room for everything written; each function gives back the position after the last element it wrote.

| Function | Does |
|---|---|
| `copy(first, last, out)`, `copy_n(first, n, out)`, `copy_if(first, last, out, pred)` | Copies |
| `move_to(first, last, out)` | Moves |
| `transform(first, last, out, op)` | Writes `op(x)` for each element |
| `prefix_sum(first, last, out)` | Writes the running totals |
| `merge(first, last, o_first, o_last, out)` | Merges two sorted ranges into one sorted range |
| `inplace_merge(first, middle, last)` | Merges the sorted halves `first, middle` and `middle, last` |
| `set_union(...)`, `set_intersection(...)`, `set_difference(...)` | The union, intersection or difference of two sorted ranges, each written once |
| `includes(first, last, o_first, o_last)` | Whether every element of the second sorted range is in the first |

`std::algorithms::Range<It>` is a pair of iterators with `first`, `last`, `begin()`, `end()` and `empty()`, so `for (int: x in r)` visits it. `equal_range` and `minmax_element` give one.

## Counting and adding up

| Function | Gives |
|---|---|
| `count(first, last, value)`, `count_if(first, last, pred)` | How many match |
| `accumulate(first, last, init)` | `init` plus every element, in order |
| `accumulate(first, last, init, op)` | `op(op(op(init, a), b), c)` and so on |
| `reduce(...)` | The same as `accumulate` |
| `for_each(first, last, func)`, `for_each_indexed(first, last, func)` | Calls `func(x)`, or `func(index, x)` with an `unsigned long int` index, on each element |

## Heaps

A heap is a range arranged so that the largest element (by `<`, or by `comp`) is first and the rest can be kept that way cheaply. These are *random access*.

| Function | Does |
|---|---|
| `make_heap(first, last)` | Arranges the range as a heap |
| `push_heap(first, last)` | Adds the element at `last - 1` to the heap before it |
| `pop_heap(first, last)` | Moves the largest element to `last - 1`, keeping the rest a heap |
| `sort_heap(first, last)` | Sorts a heap |
| `is_heap(first, last)` | Whether the range is a heap |

## Whole containers

For a container `c` with `begin()` and `end()`, these take `c` itself instead of two iterators: `sort(c)` (which picks its method as described in [How sort chooses](#how-sort-chooses)), `sort(c, comp)`, `stable_sort(c)`, `stable_sort(c, comp)`, `reverse(c)`, `count(c, value)`, `count_if(c, pred)`, `contains(c, value)`, `all_of(c, pred)`, `any_of(c, pred)`, `none_of(c, pred)`, `accumulate(c, init)`, `binary_search(c, value)`, `is_sorted(c)`, `is_sorted_descending(c)` and `for_each(c, func)`. They are chosen when the argument satisfies [`std::concepts::iterable`](core.md#stdconcepts).

## Your own containers

A class works with the algorithms when its iterators have the operators they use. A forward iterator needs `*it`, `++it` and `!=` (and `==` for a few); a random access one also needs `it + n`, `it - n`, `it - other` (a `long int`) and `it[k]`. The simplest way is to hand out pointers, as `Vector` does:

```walnut
import module.algorithms

class Scores {
public:
    array[5] int: items = {40, 10, 50, 20, 30};

    function begin() -> int* {
        return &items[0];
    } end function begin

    function end() -> int* {
        return &items[0] + 5;
    } end function end
} end class Scores

function main() -> int {
    Scores: s;
    std::algorithms::sort(s);
    int: lowest = s.items[0];
    bool: found = std::algorithms::binary_search(s, 30);
    return 0;
} end function main
```

Here `lowest` is `10` and `found` is `true`, and `for (int: x in s)` works on `Scores` too. An iterator class works the same way once it has the operators; see [Looping over your own classes](../../documentation.md#looping-over-your-own-classes).

## Reference

Every public name in `algorithms`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::algorithms`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `distance<It>` | `(It: first, It: last)` | `unsigned long int` | How many steps from `first` to `last` |
| `next<It>` | `(It: it, unsigned long int: n = 1)` | `It` | The iterator `n` steps on |
| `prev<It>` | `(It: it, unsigned long int: n = 1)` | `It` | The iterator `n` steps back |
| `iter_swap<It>` | `(It: a, It: b)` | `void` | Swaps the elements two iterators point at |
| `for_each<It, E>` | `(It: first, It: last, std::Action<E>: func)`<br>`(C&&: items, std::Action<E>: func)` | `std::Action<E>` | Calls `func` on every element, and gives `func` back |
| `for_each_indexed<It, E>` | `(It: first, It: last, function(unsigned long int, E&) -> void: func)` | `function(unsigned long int, E&) -> void` | Calls `func(index, element)` on every element |
| `count<It, T>` | `(It: first, It: last, const T&: value)`<br>`(C&&: items, const T&: value)` | `unsigned long int` | How many elements equal `value` |
| `count_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)`<br>`(C&&: items, std::Predicate<E>: pred)` | `unsigned long int` | How many elements pass `pred` |
| `find<It, T>` | `(It: first, It: last, const T&: value)` | `It` | The first element equal to `value`, or `last` |
| `find_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | The first element that passes `pred`, or `last` |
| `find_if_not<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | The first element that fails `pred`, or `last` |
| `find_last<It, T>` | `(It: first, It: last, const T&: value)` | `It` | The last element equal to `value`, or `last` |
| `find_last_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | The last element that passes `pred`, or `last` |
| `index_of<It, T>` | `(It: first, It: last, const T&: value)` | `unsigned long int` | The position of the first element equal to `value`, or `std::npos` |
| `index_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `unsigned long int` | The position of the first element that passes `pred`, or `std::npos` |
| `contains<It, T>` | `(It: first, It: last, const T&: value)`<br>`(C&&: items, const T&: value)` | `bool` | Whether an element equals `value` |
| `contains_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)`<br>`(C&&: items, std::Predicate<E>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)`<br>`(C&&: items, std::Predicate<E>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)`<br>`(C&&: items, std::Predicate<E>: pred)` | `bool` | Whether no element passes `pred` |
| `adjacent_find<It>` | `(It: first, It: last)`<br>`(It: first, It: last, function(const E&, const E&) -> bool: pred)` | `It` | The first of two neighbours that are equal (or pass `pred`), or `last` |
| `find_first_of<It, Other>` | `(It: first, It: last, Other: s_first, Other: s_last)` | `It` | The first element that equals any element of the second range, or `last` |
| `search<It, Other>` | `(It: first, It: last, Other: s_first, Other: s_last)` | `It` | Where the second range first appears as a run, or `last` |
| `search_n<It, T>` | `(It: first, It: last, unsigned long int: n, const T&: value)` | `It` | Where `n` copies of `value` first appear in a row, or `last` |
| `equal<A, B>` | `(A: first, A: last, B: other)`<br>`(A: first, A: last, B: o_first, B: o_last)` | `bool` | Whether two ranges hold equal elements in the same order |
| `mismatch<A, B>` | `(A: first, A: last, B: o_first, B: o_last)` | `unsigned long int` | The position of the first element where two ranges differ |
| `starts_with<A, B>` | `(A: first, A: last, B: p_first, B: p_last)` | `bool` | Whether the range begins with the second range |
| `ends_with<A, B>` | `(A: first, A: last, B: s_first, B: s_last)` | `bool` | Whether the range ends with the second range |
| `lexicographical_compare<A, B>` | `(A: first, A: last, B: o_first, B: o_last)` | `bool` | Whether the first range sorts before the second, element by element |
| `min_element<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `It` | The smallest element, optionally by `comp`; the first one when there are ties |
| `max_element<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `It` | The largest element, optionally by `comp` |
| `minmax_element<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `Range<It>` | The smallest and largest elements as a `Range` |
| `accumulate<It, T>` | `(It: first, It: last, T: init)`<br>`(It: first, It: last, T: init, std::Combine<T, E>: op)`<br>`(C&&: items, T: init)` | `T` | `init` combined with every element in order, by `+` or `op` |
| `reduce<It, T>` | `(It: first, It: last, T: init)`<br>`(It: first, It: last, T: init, std::Combine<T, E>: op)` | `T` | The same as `accumulate` |
| `prefix_sum<It, Out>` | `(It: first, It: last, Out: out)` | `Out` | Writes the running totals to `out` |
| `fill<It, T>` | `(It: first, It: last, const T&: value)` | `void` | Sets every element to `value` |
| `iota<It, T>` | `(It: first, It: last, T: start)` | `void` | Sets the elements to `start`, `start + 1`, and so on |
| `generate<It, E>` | `(It: first, It: last, std::Supplier<E>: gen)` | `void` | Sets every element to `gen()` |
| `copy<It, Out>` | `(It: first, It: last, Out: out)` | `Out` | Copies the range to `out` and gives the end of what was written |
| `copy_n<It, Out>` | `(It: first, unsigned long int: n, Out: out)` | `Out` | Copies `n` elements to `out` |
| `copy_if<It, Out, E>` | `(It: first, It: last, Out: out, std::Predicate<E>: pred)` | `Out` | Copies the elements that pass `pred` to `out` |
| `move_to<It, Out>` | `(It: first, It: last, Out: out)` | `Out` | Moves the range to `out` |
| `transform<It, Out, E, U>` | `(It: first, It: last, Out: out, std::Transform<E, U>: op)` | `Out` | Writes `op(x)` for each element to `out` |
| `transform_in_place<It, E>` | `(It: first, It: last, std::Transform<E, E>: op)` | `void` | Replaces each element with `op(x)` |
| `replace<It, T>` | `(It: first, It: last, const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value` and gives how many |
| `replace_if<It, T, E>` | `(It: first, It: last, std::Predicate<E>: pred, const T&: new_value)` | `unsigned long int` | Replaces every element that passes `pred` and gives how many |
| `remove_if<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | Moves the elements that fail `pred` to the front and gives the new end |
| `remove<It, T>` | `(It: first, It: last, const T&: value)` | `It` | Moves the elements not equal to `value` to the front and gives the new end |
| `unique<It, E>` | `(It: first, It: last, function(const E&, const E&) -> bool: same)`<br>`(It: first, It: last)` | `It` | Removes runs of equal neighbours (or ones `same` matches), keeping the first, and gives the new end |
| `reverse<It>` | `(It: first, It: last)`<br>`(C&&: items)` | `void` | Reverses the order |
| `rotate<It>` | `(It: first, It: middle, It: last)` | `It` | Turns the range so `middle` comes first, and gives where `first` ended up |
| `rotate_left<It>` | `(It: first, It: last, unsigned long int: n = 1)` | `void` | Moves every element `n` places towards the front, wrapping around |
| `rotate_right<It>` | `(It: first, It: last, unsigned long int: n = 1)` | `void` | Moves every element `n` places towards the back, wrapping around |
| `swap_ranges<A, B>` | `(A: first, A: last, B: other)` | `B` | Swaps two ranges element by element |
| `shuffle<It>` | `(It: first, It: last)` | `void` | Puts the elements in a random order |
| `partition<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | Moves the elements that pass `pred` to the front and gives where the rest start |
| `stable_partition<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `It` | The same, keeping each group's order |
| `is_partitioned<It, E>` | `(It: first, It: last, std::Predicate<E>: pred)` | `bool` | Whether every element that passes `pred` comes before every one that fails |
| `is_sorted_until<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `It` | The first element out of ascending order (or out of `comp`'s order), or `last` |
| `is_sorted_until_descending<It>` | `(It: first, It: last)` | `It` | The first element out of descending order, or `last` |
| `is_sorted<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)`<br>`(C&&: items)` | `bool` | Whether the range is in ascending order, or `comp`'s order |
| `is_sorted_descending<It>` | `(It: first, It: last)`<br>`(C&&: items)` | `bool` | Whether the range is in descending order |
| `sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)`<br>`(C&&: items)`<br>`(C&&: items, std::Compare<E>: comp)` | `void` | Sorts in ascending order (or by `comp`), keeping equal elements in their order. Adaptive: fast on data that's nearly sorted |
| `sort_unstable<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)`<br>`(C&&: items)`<br>`(C&&: items, std::Compare<E>: comp)` | `void` | Sorts as fast as possible, without keeping equal elements in order |
| `unstable_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | The same as `sort_unstable` |
| `auto_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)`<br>`(It: first, It: last, bool: descending)`<br>`(C&&: items)`<br>`(C&&: items, std::Compare<E>: comp)` | `void` | Sorts by whichever method is fastest for the data, without keeping equal elements in order |
| `sort_descending<It>` | `(It: first, It: last)` | `void` | Sorts in descending order, stably |
| `sort_unstable_descending<It>` | `(It: first, It: last)` | `void` | Sorts in descending order, as fast as possible |
| `auto_sort_descending<It>` | `(It: first, It: last)` | `void` | Sorts in descending order by the fastest method |
| `sort_by<It, E, K>` | `(It: first, It: last, std::Transform<E, K>: key)` | `void` | Sorts by `key(x)`, stably |
| `sort_by_descending<It, E, K>` | `(It: first, It: last, std::Transform<E, K>: key)` | `void` | Sorts by `key(x)`, largest first, stably |
| `intro_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with introsort (quicksort falling back to heapsort) |
| `stable_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)`<br>`(C&&: items)`<br>`(C&&: items, std::Compare<E>: comp)` | `void` | The same as `sort` |
| `stable_sort_descending<It>` | `(It: first, It: last)` | `void` | The same as `sort_descending` |
| `stable_sort_by<It, E, K>` | `(It: first, It: last, std::Transform<E, K>: key)` | `void` | The same as `sort_by` |
| `stable_sort_by_descending<It, E, K>` | `(It: first, It: last, std::Transform<E, K>: key)` | `void` | The same as `sort_by_descending` |
| `merge_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with merge sort, stably |
| `quick_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with quicksort |
| `heap_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with heapsort |
| `insertion_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with insertion sort, stably; quick for short or nearly sorted ranges |
| `selection_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with selection sort |
| `bubble_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with bubble sort, stably |
| `cocktail_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with cocktail shaker sort, stably |
| `gnome_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with gnome sort, stably |
| `shell_sort<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Sorts with Shell sort |
| `counting_sort<It>` | `(It: first, It: last, bool: descending = false)` | `void` | Sorts integers by counting each value; best for a small range of values |
| `radix_sort<It>` | `(It: first, It: last)` | `void` | Sorts integers digit by digit |
| `partial_sort<It, E>` | `(It: first, It: middle, It: last, std::Compare<E>: comp)`<br>`(It: first, It: middle, It: last)` | `void` | Puts the smallest elements, sorted, before `middle`; the rest are in no order |
| `nth_element<It, E>` | `(It: first, It: nth, It: last, std::Compare<E>: comp)`<br>`(It: first, It: nth, It: last)` | `void` | Puts the element that belongs at `nth` there, with smaller ones before it and larger after |
| `make_heap<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Arranges the range as a max-heap |
| `push_heap<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Adds the last element to the heap before it |
| `pop_heap<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Moves the largest element to the end and keeps the rest a heap |
| `sort_heap<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `void` | Turns a heap into a sorted range |
| `is_heap<It, E>` | `(It: first, It: last, std::Compare<E>: comp)`<br>`(It: first, It: last)` | `bool` | Whether the range is a heap |
| `lower_bound<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `It` | In a sorted range, the first element not less than `value` |
| `upper_bound<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `It` | In a sorted range, the first element greater than `value` |
| `equal_range<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `Range<It>` | In a sorted range, the run of elements equal to `value` |
| `binary_search<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)`<br>`(C&&: items, const T&: value)` | `bool` | Whether a sorted range holds `value` |
| `binary_find<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `It` | An element equal to `value` in a sorted range, or `last` |
| `exponential_search<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `It` | Finds `value` in a sorted range by doubling steps and then a binary search; good when it's near the front |
| `interpolation_search<It, T>` | `(It: first, It: last, const T&: value)` | `It` | Finds a number in a sorted, evenly spread range by guessing its position; or `last` |
| `fibonacci_search<It, T, E>` | `(It: first, It: last, const T&: value, std::Compare<E>: comp)`<br>`(It: first, It: last, const T&: value)` | `It` | Finds `value` in a sorted range with Fibonacci-sized steps; or `last` |
| `merge<A, B, Out, E>` | `(A: first, A: last, B: o_first, B: o_last, Out: out, std::Compare<E>: comp)`<br>`(A: first, A: last, B: o_first, B: o_last, Out: out)` | `Out` | Merges two sorted ranges into `out` |
| `inplace_merge<It, E>` | `(It: first, It: middle, It: last, std::Compare<E>: comp)`<br>`(It: first, It: middle, It: last)` | `void` | Merges the sorted halves before and after `middle` in place |
| `set_union<A, B, Out>` | `(A: first, A: last, B: o_first, B: o_last, Out: out)` | `Out` | Writes the elements in either sorted range to `out` |
| `set_intersection<A, B, Out>` | `(A: first, A: last, B: o_first, B: o_last, Out: out)` | `Out` | Writes the elements in both sorted ranges to `out` |
| `set_difference<A, B, Out>` | `(A: first, A: last, B: o_first, B: o_last, Out: out)` | `Out` | Writes the elements of the first sorted range that aren't in the second to `out` |
| `includes<A, B>` | `(A: first, A: last, B: o_first, B: o_last)` | `bool` | Whether every element of the second sorted range is in the first |

### `std::algorithms::Range<It>` (struct)

A pair of iterators, as `minmax_element` and `equal_range` give.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `first` (field) | | `It` | The start |
| `last` (field) | | `It` | The end |
| `Range(...)` | `()`<br>`(It: a, It: b)` | — | An empty range, or from `a` to `b` |
| `begin` | `()` | `It` | The start |
| `end` | `()` | `It` | The end |
| `empty` | `()` | `bool` | Whether it holds nothing |

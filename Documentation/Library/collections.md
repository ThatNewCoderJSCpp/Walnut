# collections

`collections` has the containers most programs need: growable arrays, linked lists, double-ended queues, stacks, queues, priority queues, hash maps and sets, maps and sets that keep the order things were added in, counters, maps with default values, sorted maps and sets, tries for prefix search, caches, pairs and tuples, fixed-size sets of bits, and views over memory.

`Vector` is C++'s `std::vector`, and `DynamicArray`, `SmallVector`, `TrieMap` and `Trie` are Fizmo's containers of the same names, used from Walnut as [C++ classes](../../documentation.md#using-c-classes). The other containers are written in Walnut.

```walnut
import module.collections
```

Everything in `collections` is in the namespace `std::collections`. `import module.collections as col` makes `col::` a shorter name for it, and `using std::collections::Vector;` brings in one name.

## Contents

1. [A first example](#a-first-example)
2. [Choosing a container](#choosing-a-container)
3. [What every container has](#what-every-container-has)
4. [Vector](#vector)
5. [DynamicArray](#dynamicarray)
6. [SmallVector](#smallvector)
7. [Span](#span)
8. [LinkedList](#linkedlist)
9. [Deque](#deque)
10. [Stack and Queue](#stack-and-queue)
11. [PriorityQueue](#priorityqueue)
12. [UnorderedMap](#unorderedmap)
13. [UnorderedSet](#unorderedset)
14. [OrderedMap and OrderedSet](#orderedmap-and-orderedset)
15. [Counter](#counter)
16. [DefaultMap](#defaultmap)
17. [Map and Set](#map-and-set)
18. [TrieMap and Trie](#triemap-and-trie)
19. [Cache](#cache)
20. [Pair](#pair)
21. [Tuple](#tuple)
22. [Bitset](#bitset)
23. [Searching, sorting and more](#searching-sorting-and-more)
24. [WhereQuery](#wherequery)
25. [Hashing](#hashing)
26. [Errors](#errors)
27. [What the element type needs](#what-the-element-type-needs)

## A first example

```walnut
import module.collections
import module.io

using std::collections::Vector;
using std::collections::UnorderedMap;

function main() -> int {
    Vector<string>: words{"pear", "fig", "pear", "apple"};
    words.push_back("fig");

    UnorderedMap<string, int>: counts;
    for (const string&: w in words) {
        counts[w] += 1;
    }

    words.sort();
    for (const string&: w in words) {
        std::io::print(w, " ");
    }
    std::io::println();
    std::io::println("pears: ", counts["pear"], ", kinds: ", counts.size());
    return 0;
} end function main
```

This prints `apple fig fig pear pear` and `pears: 2, kinds: 3`.

## Choosing a container

| Container | Is | Good at |
|---|---|---|
| `Vector<T>` | A growable array (C++'s `std::vector`) | The default choice: fast indexing, fast adding and removing at the end |
| `DynamicArray<T>` | Fizmo's growable array | Like `Vector`, plus adding and removing at the front, constant-time unordered removal and the [Fizmo extras](#fizmo-array-extras); measured faster than `Vector` at copying, resizing, and inserting or removing `string`s near the front (`Tools/benchmarks/containers.wal`) |
| `SmallVector<T, N>` | Fizmo's array that keeps its first `N` elements inside itself | Many small lists, without allocating memory for each |
| `Span<T>` | A view of elements stored somewhere else | Passing part or all of an array to a function without copying |
| `LinkedList<T>` | A doubly linked list | Adding and removing at both ends; elements never move |
| `Deque<T>` | A ring buffer | Adding and removing at both ends with fast indexing |
| `Stack<T>` | Last in, first out | `push`, `pop`, `top` |
| `Queue<T>` | First in, first out | `push`, `pop`, `front` |
| `PriorityQueue<T>` | A binary heap | Always taking the largest (or smallest) element next |
| `UnorderedMap<K, V>` | A hash table | Looking up a value by key in constant time |
| `UnorderedSet<T>` | A hash table of keys only | Fast membership tests |
| `OrderedMap<K, V>` | A hash table that remembers the order keys were added in (like a Python `dict`) | Lookups by key, and loops in the order things arrived |
| `OrderedSet<T>` | The same for keys only | Removing duplicates while keeping the first-seen order |
| `Counter<T>` | An `OrderedMap` from values to how many times each was seen (like Python's `Counter`) | Tallies, histograms, "most common" lists |
| `DefaultMap<K, V>` | A hash table that makes a value for a missing key (like Python's `defaultdict`) | Grouping things into lists or sums without checking for the key first |
| `Map<K, V>` | A red-black tree of keys and values | Visiting keys in order; finding the nearest key |
| `Set<T>` | A red-black tree of values | Visiting values in order; the `i`th smallest value |
| `TrieMap<V>` | Fizmo's trie from strings to values | Autocomplete, prefix search, "did you mean" |
| `Trie` | Fizmo's trie of strings (also called `TrieSet`) | The same for a set of words |
| `Cache<K, V>` | A map that forgets the least recently used entries | Keeping results that are expensive to make, up to a size limit |
| `Pair<A, B>` | Two values | Returning or storing two things together |
| `Tuple<Ts...>` | Any number of values, each of its own type | Returning or storing several things together |
| `Bitset<N>` | `N` bits packed into 64-bit words (C++'s `std::bitset`) | Sets of small numbers, masks, grids of on/off cells |

## What every container has

- `size()` gives the number of elements as an `unsigned long int`, and `empty()` is `true` when there are none. Every size, count, capacity and index in this module is an `unsigned long int`; a `long int` has to be cast (`v[static_cast<unsigned long int>(i)]`), so a negative index can't slip in.
- `clear()` removes every element (not on `Span`, which doesn't own its elements).
- `for (T: x in c)` visits every element in order. Containers that hand out references (`Vector`, `DynamicArray`, `SmallVector`, `Span`, `LinkedList`, `Deque`, `UnorderedMap`, `Map`) let the loop change elements with `T&: x`. See [Looping over your own classes](../../documentation.md#looping-over-your-own-classes) for how this works.
- `for (T: x in c.backwards())` visits them from the last to the first, without copying. `rbegin()` and `rend()` give the iterators it uses, and each container names its iterator types `Iterator` and `ReverseIterator`; they come from [iterators](iterators.md#going-backwards).
- Containers that own their elements copy deeply: `Vector<int>: b = a;` makes an independent copy. Moving one with `std::move` takes over its memory and leaves the source empty.
- Indexes are `unsigned long int`, start at `0`, and are checked: an index out of range throws a [`std::errors::collection_error`](#errors), and so does taking an element from an empty container.
- `Vector`, `DynamicArray` and `SmallVector` also take a [hardware integer](../../documentation.md#hardware-numbers) in `[]`, such as `std::hardware_int`, and check it with plain machine arithmetic, so `v[i]` in a tight loop costs about what it does in C++. It is checked the same way and throws the same error. A negative hardware index throws a `collection_error` too. Indexing with a Walnut integer uses the `unsigned long int` version.
- `find(value)` gives the index of the first match, or `undefined` when there is none (check with `i is undefined`). `contains(value)` gives a `bool`.

## Vector

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: v{5, 3, 9};
    v.push_back(1);
    v.insert(0, 7);
    int: last = v.pop_back();
    v.sort();
    unsigned long int: where = v.find(9);
    bool: has = v.contains(4);
    auto: zeros = std::collections::Vector<int>::filled(3, 0);
    return 0;
} end function main
```

Here `last` is `1`, `v` holds `3 5 7 9`, `where` is `3`, `has` is `false` and `zeros` holds three `0`s.

`emplace_back` builds the element where it will live instead of building it first and copying or moving it in. The arguments go straight to `T`'s constructor; a class with no matching constructor but public fields is built from them in order, as with `T{a, b}`. It gives back a reference to the new element, so it can be filled in further:

```walnut
std::collections::Vector<Person>: people;
Person&: p = people.emplace_back("Ada", 36);
people.emplace_back();
```

`DynamicArray` and `SmallVector` have the same `emplace_back`. Because the reference it gives back can change the element, `emplace_back` forgets any [known order](#known-order), the same as taking `back()`; use `push_back` to keep it when the new value still fits.

A `Vector<T>` is a C++ `std::vector`, so it grows and moves its elements the same way. The one difference is `Vector<bool>`, which stores one byte per element instead of packing bits like C++'s `std::vector<bool>`, so `v[i]` gives a real `bool&`.

| Method | Does |
|---|---|
| `Vector<T>: v;`, `Vector<T>: v{a, b, c};` | An empty vector, or one holding the given values |
| `Vector<T>::filled(n, value)` | `n` copies of `value` |
| `v[i]`, `at(i)` | The element at `i` |
| `front()`, `back()` | The first and last elements |
| `push_back(value)`, `pop_back()` | Add at the end, or remove the last element and give it back |
| `emplace_back(args...)` | Build a new last element in place from `args` and give a reference to it |
| `insert(i, value)`, `erase(i)` | Add before position `i`, or remove the element at `i` and give it back |
| `remove(value)` | Remove every element equal to `value`; gives how many were removed |
| `resize(n)`, `resize(n, value)` | Grow (filling with `T()` or `value`) or shrink to `n` elements |
| `reserve(n)`, `capacity()`, `shrink_to_fit()` | Control how much memory is set aside |
| `extend(other)` | Append all of another vector |
| `reverse()`, `sort()` | Reverse, or sort from smallest to largest with `<`, picking the fastest method for the element type |
| `swap(other)` | Exchange contents with another vector |
| `data()`, `begin()`, `end()` | Pointers to the elements |
| `==`, `!=` | Compare element by element |

## DynamicArray

`DynamicArray<T>` is Fizmo's `fizmo::collections::DynamicArray`. It grows like a `Vector`, and also adds and removes at the front.

```walnut
import module.collections

function main() -> int {
    unsigned long int: n = 4;
    std::collections::DynamicArray<int>: grid(n, -1);
    grid[2] = 5;
    grid.push_front(9);
    int: first = grid.pop_front();
    auto: fixed = std::collections::DynamicArray<string>::of("a", "b");
    grid.resize(6);
    return 0;
} end function main
```

Here `first` is `9` and `grid` ends as `-1 -1 5 -1 0 0`.

- `DynamicArray<T>: a(n)` makes `n` elements of `T()`, and `a(n, value)` makes `n` copies of `value`. `DynamicArray<T>::of(a, b, c)` makes one from values.
- It has the methods of [`Vector`](#vector) except `filled` and `extend`, plus `push_front(value)`, `pop_front()` and `fill(value)`.
- `as_span()` gives a [`Span`](#span) over its elements.
- It also has the extra Fizmo methods listed in [Fizmo array extras](#fizmo-array-extras), and the [parallel methods](#parallel-methods).

## SmallVector

`SmallVector<T, N>` is Fizmo's `fizmo::collections::SmallVector`. It works like `Vector<T>`, but its first `N` elements live inside the object itself, so a short list needs no memory allocation. Past `N`, it moves everything to the heap and grows like a `Vector`. When `N` is left out (or `0`), it's picked from the element's size: as many as fit in 128 bytes, but at least 4 and at most 64, so 8 `int`s, 4 `string`s or 32 `char`s.

```walnut
import module.collections

function main() -> int {
    std::collections::SmallVector<int, 4>: s{1, 2, 3};
    bool: before = s.is_inline();
    s.push_back(4);
    s.push_back(5);
    bool: after = s.is_inline();
    return 0;
} end function main
```

Here `before` is `true` and `after` is `false`.

It has the methods of [`Vector`](#vector) except `filled` and `extend`, plus `is_inline()`, which is `true` while the elements still fit inside the object, `push_front(value)`, `pop_front()` and `fill(value)`. It also has the [Fizmo array extras](#fizmo-array-extras) and the [parallel methods](#parallel-methods).

### Fizmo array extras

`DynamicArray` and `SmallVector` have these methods on top of the `Vector` ones. Indexes are checked the same way, so an index or range outside the array throws a [`collection_error`](#errors).

| Method | Does |
|---|---|
| `remaining_capacity()`, `memory_usage()`, `max_size()` | Free slots before the next allocation, bytes the array uses, and the most elements it can hold |
| `needs_reallocation()`, `needs_reallocation(n)` | Whether adding 1 (or `n`) elements would allocate |
| `try_reserve(n)` | Reserve room for `n` elements; `false` instead of an error when memory runs out |
| `ensure_capacity(n)`, `shrink()`, `deallocate()` | Grow capacity to at least `n` (rounding up like `push_back` does), give back unused room, or free everything |
| `DynamicArray<T>::with_capacity(n)` | An empty array with room for `n` elements |
| `assign(n, value)` | Replace everything with `n` copies of `value` |
| `resize_uninit(n)` | Resize without filling new elements; only for [hardware types](../../documentation.md#hardware-numbers), whose new elements hold whatever was in memory |
| `is_valid_index(i)`, `get(i)`, `checked(i)`, `get_or(i, fallback)` | Check an index, read with a check, or read with a fallback for a missing index |
| `middle()`, `middle_index()` | The element at `size() / 2`, and that index |
| `cbegin()`, `cend()`, `crbegin()`, `crend()` | Read-only iterators |
| `span()`, `span(start, stop)` | A [`Span`](#span) over all or part of the array |
| `to_array()`, `copy()`, `copy_from(other)`, `move_from(other)` | Copies, or take over another array's elements (leaving it empty) |
| `emplace(i, args...)`, `emplace_front(args...)` | Build an element in place at `i` or at the front |
| `pop(i)`, `pop_at(i)` | The same as `erase(i)` |
| `pop_back_count(n)`, `pop_front_count(n)` | Remove the last or first `n` elements and give them back as an array |
| `remove_back()`, `remove_back(n)`, `remove_front()`, `remove_front(n)` | Remove elements without giving them back |
| `pop_unordered(i)`, `pop_at_unordered(i)` | Remove element `i` in O(1) by moving the last element into its place |
| `pop_unordered(start, stop)` | Remove a range in O(range) by filling the hole from the end, and give the removed elements back |
| `pop_if(pred)`, `pop_if_unordered(pred)` | Remove every element `pred` accepts and give them back, keeping the rest in order (or not) |
| `pop_by_value(v)`, `pop_by_value_unordered(v)` | The same for elements equal to `v` |
| `remove_by_value(v)`, `remove_by_value_unordered(v)` | Remove every element equal to `v`; gives how many |
| `take_range(source, start, stop)` | Move `source`'s elements in `[start, stop)` to the end of this array |
| `replace_at(indices, value)`, `replace_by_value(old, new)` | Set the listed elements, or replace every `old` |
| `copy_within(from, count, to)`, `move_within(from, count, to)` | Copy or move `count` elements inside the array; the ranges may overlap |
| `swap_ranges(a, b, count)` | Swap two ranges that don't overlap |
| `reset()`, `deep_reset()` | Set every element to `T()` |
| `generate(make)`, `generate(start, stop, make)` | Set elements to `make()` |
| `iota(start)`, `iota(start, step)` | Set elements to `start`, `start + step`, and so on |
| `transform_in_place(f)`, `transform_in_place(start, stop, f)` | `transform`, optionally on a range |
| `partition_in_place(pred)`, `stable_partition_in_place(pred)`, `unsecure_shuffle()` | The same as `partition`, `stable_partition` and `shuffle` |
| `count_value(v)`, `count_value(v, start, stop)`, `index_of(v)` | Count matches (in a range), or find the first one. Fizmo calls the first `count_of`; `count_of` is a Walnut keyword |
| `find_indices(v)`, `find_indices_if(pred)` | Every matching index, as a `Vector<unsigned long int>` |
| `find_subsequence(needle)`, `find_last_subsequence(needle)`, `contains_subsequence(needle)`, `count_subsequence(needle)` | Look for a run of elements (another array of the same kind); `undefined` when it isn't there, like `find` |
| `min_max()`, `min_max_index()`, `min_element_index()`, `max_element_index()` | Smallest and largest elements or their indexes, as a [`Pair`](#pair) |
| `equal_range(v)`, `exponential_search(v)`, `fibonacci_search(v)` | Searches for a sorted array; the two searches give `undefined` when `v` isn't there |
| `mean()`, `product()` | The average (as a `double`) and the product |
| `frequency()` | Each distinct element with how often it appears, as `Vector<Pair<T, unsigned long int>>` in order of first appearance |
| `hash()`, `equals(other)`, `equals(other, same)`, `compare(other)` | A hash of all elements, equality (optionally with your own test), and lexicographic order (`-1`, `0` or `1`) |
| `accumulate_if(init, pred, op)`, `reduce(op)`, `reduce(init, op)`, `fold_right(init, op)`, `fold_right(op)` | Folds; `reduce(op)` and `fold_right(op)` start from an element and throw on an empty array |
| `scan(init, op)`, `scan(op)`, `prefix_sum()` | Running results, one per element |
| `map_indexed(f)`, `filter_indexed(pred)`, `flat_map(f)`, `zip_with(other, f)` | `map` and `filter` that also get the index, mapping to many, and combining two arrays element by element |
| `take_while(pred)`, `drop_while(pred)` | The leading run that passes, or everything after it |
| `group_by(key)` | Elements grouped by `key(element)`, in order of each key's first appearance, as `Vector<DynamicArray<T>>` |
| `chunks(n)`, `windows(n)` | Spans over consecutive pieces of `n` elements, or every run of `n`; they look at the array, so don't resize it while you use them |
| `split(delimiter, keep_empty = true)`, `split_if(pred, keep_empty = true)` | Pieces between delimiters |
| `concat(other)`, `union_with(other)`, `intersect(other)`, `difference(other)` | Joined, or set-like combinations that keep this array's order |
| `stable_sorted()`, `stable_sorted(comp)` | A stably sorted copy |
| `counting_sort_desc()`, `radix_sort_lsd()`, `radix_sort_msd()`, `radix_sort_lsd_desc()`, `radix_sort_msd_desc()` | Names Fizmo uses for `counting_sort(true)` and `radix_sort()` (which already picks LSD or MSD by key width), and their descending forms |

`release()` hands the elements over as a plain C++ array and leaves the array empty, the way `std::unique_ptr::release` gives up what it owns. The array is a new allocation made with `new T[size()]`, with the elements moved into it, so read `size()` first if you need the count, and free the array with `delete[]` when you're done. It gives `nullptr` for an empty array (and `delete[] nullptr` does nothing).

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::DynamicArray<int>: d;
    d.push_back(4);
    d.push_back(2);
    const unsigned long int: count = d.size();
    int*: raw = d.release();
    std::io::println(count, " ", raw[0] + raw[1], " ", d.size());
    delete[] raw;
    return 0;
} end function main
```

This prints `2 6 0`. Nothing frees the array for you. `release()` returns [`owned[] T*`](../../documentation.md#safe-code), so safe code can take the pointer and has to `delete[]` it (or hand it on) exactly once; dropping the result is an error there. Safe code still can't index the pointer outside an `unsafe` block, so to use the elements, use [`std::memory::unique_array_from(array)`](memory.md#uniquearray-and-sharedarray) instead, which does the same and gives the elements back in a `UniqueArray` that frees itself. Fizmo's `set_size_unchecked()` isn't offered, because it makes elements that were never built.

### Parallel methods

`Vector`, `DynamicArray` and `SmallVector` can spread work over several threads. Every method takes an optional `threads` count; `0` (the default) means "decide": short arrays run on the calling thread, and longer ones use up to one thread per core. `std::collections::set_parallel_threads(n)` caps how many threads the automatic choice uses (`0` puts it back to one per core), and `std::collections::parallel_threads()` tells you the current cap.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::DynamicArray<int>: v;
    for (int: i = 0; i < 1000000; i++) {
        v.push_back(i % 1000);
    }
    v.parallel_for_each([](int&: x) -> void { x = x * 2; });
    std::io::println(v.parallel_count(10), " ", v.parallel_count_if([](const int&: x) -> bool { return x > 1990; }));
    v.parallel_sort();
    std::io::println(v[0], " ", v.parallel_max());
    return 0;
} end function main
```

This prints `1000 4000` and then `0 1998`.

| Method | Does |
|---|---|
| `parallel_for_each(f)`, `parallel_for_each_indexed(f)` | Call `f(element)` (or `f(index, element)`) for every element; each element goes to exactly one thread |
| `parallel_transform(f)` | Replace every element with `f(element)` |
| `parallel_sort()`, `parallel_stable_sort()` | Sort in the same order as `sort()`; for numbers, characters, `bool` and `string` |
| `parallel_sort(comp)`, `parallel_stable_sort(comp)` | Sort with your own comparison; `comp` is called from several threads at once |
| `parallel_count(v)`, `parallel_find(v)`, `parallel_contains(v)` | Count, find the first index of (`undefined` when missing, like `find`), or look for a value |
| `parallel_count_if(pred)`, `parallel_find_if(pred)`, `parallel_any_of(pred)`, `parallel_all_of(pred)`, `parallel_none_of(pred)` | The same with a test; searches stop early once an answer is known |
| `parallel_min()`, `parallel_max()`, `parallel_min_index()`, `parallel_max_index()`, `parallel_sum()` | Smallest, largest and total; `min` and `max` use the same order as `sort()`, so special values like `nan` sort last |
| `parallel_reduce(init, combine)` | Combine all elements with `combine`, which must be associative because the pieces are combined in a different grouping |

**Safety.** While a parallel method runs, the collection is marked as busy, and these mistakes stop the program with a `collection error` that names what happened, instead of corrupting memory:

- changing the collection's size or order (adding, removing, sorting, clearing, swapping and so on) from any thread, including from inside the callback;
- reaching its elements through the collection itself (`v[i]`, `v.data()`, a `for` loop over `v`) while a parallel method is changing them;
- starting a parallel method that changes the elements while another parallel method is still reading the collection, or the other way round. Several parallel reads at once are fine.

A parallel method called from inside another parallel callback runs on the calling thread, so threads never multiply. An exception thrown by a callback stops the other threads early and is rethrown on the calling thread once they've all finished. Each thread gets its own copy of the callback, so a lambda that captures by value (`[=]`) has private copies of its captured variables; anything captured by reference (`[&]`) is shared by all threads, so protect it with an [`Atomic`](threading.md#atomic) or a [`Mutex`](threading.md#mutexes). `parallel_sum` and `parallel_reduce` add in a different order than `sum()`, so floating-point totals can differ in the last digits, and an integer total that overflows to `inf` partway through can come out differently.

Searching doesn't need the `parallel_` methods to be fast: `contains`, `find` and `count` on numbers, characters, `bool` and `string` run as compiled C++ (with SIMD for [hardware types](../../documentation.md#hardware-numbers)), and switch to threads by themselves on arrays of about half a million elements or more. `min`, `max`, `min_index`, `max_index` and `sum` also run as compiled C++ for those types.

## Span

A `Span<T>` is a pointer and a length: it looks at elements that belong to something else, and copying it doesn't copy them. Changing an element through a span changes the original. The span must not outlive the elements it looks at.

```walnut
import module.collections

function total(std::collections::Span<int>: s) -> int {
    int: t = 0;
    for (int: x in s) {
        t += x;
    }
    return t;
} end function total

function main() -> int {
    std::collections::Vector<int>: v{4, 1, 3, 2};
    std::collections::Span<int>: all(v);
    int: everything = total(all);
    int: middle = total(all.subspan(1, 2));
    all.sort();
    return 0;
} end function main
```

Here `everything` is `10`, `middle` is `4`, and sorting the span sorts `v`.

- `Span<T>(pointer, count)` or `Span<T>(vector)`.
- `subspan(offset, count)`, `first(n)` and `last(n)` give smaller views.
- `[]`, `at`, `front`, `back`, `data`, `find`, `contains`, `fill(value)` and `sort()`.

## LinkedList

```walnut
import module.collections

function main() -> int {
    std::collections::LinkedList<string>: list{"b", "c"};
    list.push_front("a");
    list.push_back("d");
    string: first = list.pop_front();
    list.reverse();
    return 0;
} end function main
```

Here `first` is `"a"` and `list` ends as `d c b`.

- `push_front`, `push_back`, `pop_front` and `pop_back` take constant time.
- `insert(i, value)`, `erase(i)`, `list[i]` and `at(i)` walk to position `i`, so they take time proportional to `i`.
- `remove(value)`, `find`, `contains`, `reverse()`, `front()` and `back()`.

## Deque

A `Deque<T>` adds and removes at both ends in constant time, and also indexes in constant time.

```walnut
import module.collections

function main() -> int {
    std::collections::Deque<int>: d{2, 3};
    d.push_front(1);
    d.push_back(4);
    int: second = d[1];
    int: front = d.pop_front();
    return 0;
} end function main
```

Here `second` is `2` and `front` is `1`. It has `push_front`, `push_back`, `pop_front`, `pop_back`, `front`, `back`, `[]`, `at`, `find`, `contains` and `clear`.

## Stack and Queue

```walnut
import module.collections

function main() -> int {
    std::collections::Stack<int>: stack;
    stack.push(1);
    stack.push(2);
    int: top = stack.pop();

    std::collections::Queue<string>: queue;
    queue.push("first");
    queue.push("second");
    string: next = queue.pop();
    return 0;
} end function main
```

Here `top` is `2` and `next` is `"first"`.

- `Stack<T>`: `push`, `pop` (removes and gives back the top), `top`, `size`, `empty`, `clear`.
- `Queue<T>`: `push` (at the back), `pop` (removes and gives back the front), `front`, `back`, `size`, `empty`, `clear`.

## PriorityQueue

`PriorityQueue<T>` always gives back its largest element first, using `<`. `PriorityQueue<T, false>` gives back the smallest first.

```walnut
import module.collections

function main() -> int {
    std::collections::PriorityQueue<int>: high{5, 1, 9};
    std::collections::PriorityQueue<int, false>: low{5, 1, 9};
    int: biggest = high.pop();
    int: smallest = low.pop();
    return 0;
} end function main
```

Here `biggest` is `9` and `smallest` is `1`. It has `push`, `pop`, `top`, `size`, `empty` and `clear`. Adding and removing take time proportional to the logarithm of the size.

## UnorderedMap

`UnorderedMap<K, V>` is a hash table from keys to values. Keys are found with [`hash_of`](#hashing) and `==`.

```walnut
import module.collections

function main() -> int {
    std::collections::UnorderedMap<string, int>: ages;
    ages["ann"] = 31;
    ages.set("bob", 25);
    ages["ann"] += 1;
    bool: added = ages.insert("bob", 99);
    int: missing = ages.get("zed", -1);
    int*: found = ages.find("bob");
    int: total = 0;
    for (auto: [name, age] in ages) {
        total += age;
    }
    ages.remove("bob");
    return 0;
} end function main
```

Here `ages["ann"]` is `32`, `added` is `false` (the key was already there, so nothing changed), `missing` is `-1`, `*found` is `25` and `total` is `57`.

| Method | Does |
|---|---|
| `m[key]` | The value for `key`, adding `V()` first if the key is new |
| `at(key)` | The value for `key`; throws a `std::errors::collection_error` if it's missing |
| `get(key, fallback)` | The value for `key`, or `fallback` if it's missing |
| `find(key)` | A pointer to the value, or `nullptr` if it's missing |
| `set(key, value)` | Add the key or replace its value |
| `insert(key, value)` | Add the key only if it's new; `true` if it was added |
| `contains(key)`, `remove(key)` | Check for, or remove, a key |
| `keys()`, `values()` | All keys or all values, as a `Vector` |
| `reserve(n)` | Make room for `n` keys without growing again |

- Looping over a map gives a [`Pair<K, V>&`](#pair) for each key, in no particular order. Change values through it freely, but don't change keys that way.
- Adding keys can move entries around, so a pointer from `find` or a reference from `m[key]` is only good until the next key is added.

## UnorderedSet

```walnut
import module.collections

function main() -> int {
    std::collections::UnorderedSet<int>: seen{3, 1, 3, 2};
    bool: fresh = seen.insert(5);
    bool: again = seen.insert(3);
    seen.remove(1);
    return 0;
} end function main
```

Here `seen` holds `3`, `2` and `5`, `fresh` is `true` and `again` is `false`. It has `insert`, `contains`, `remove`, `clear` and `to_vector()`, and loops visit its values in no particular order.

## OrderedMap and OrderedSet

`OrderedMap<K, V>` is a hash table, like `UnorderedMap`, that also remembers the order keys were first added in, the way a Python `dict` does. Loops visit the entries in that order, and the keys only need `==` and [`hash_of`](#hashing), not `<`.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::OrderedMap<string, int>: stock;
    stock["pears"] = 4;
    stock.set("figs", 9);
    stock["apples"] = 2;
    stock["pears"] += 1;
    stock.move_to_end("pears");
    for (auto: [name, count] in stock) {
        std::io::print(name, "=", count, " ");
    }
    std::io::println();
    int: figs = stock.pop("figs");
    std::io::println(figs, " ", stock.size(), " ", stock.first().first);
    return 0;
} end function main
```

This prints `figs=9 apples=2 pears=5` and then `9 2 apples`.

| Method | Does |
|---|---|
| `m[key]`, `at(key)`, `get(key, fallback)`, `find(key)` | The same as on [`UnorderedMap`](#unorderedmap); `m[key]` adds a new key at the end |
| `set(key, value)`, `insert(key, value)` | Add or replace, or add only if new; a key that is already there keeps its place |
| `contains(key)`, `index_of(key)` | Whether the key is there, and its position (`std::npos` if it isn't) |
| `entry(i)` | The `Pair<K, V>` at position `i` |
| `first()`, `last()` | The oldest and newest entries |
| `remove(key)`, `pop(key)` | Remove a key; `pop` gives its value back and throws if the key is missing |
| `pop_first()`, `pop_last()` | Remove and give back the oldest or newest entry |
| `move_to_end(key)`, `move_to_front(key)` | Change a key's place |
| `keys()`, `values()`, `items()` | Everything, in order, as a `Vector` |
| `update(other)` | `set` every entry of another `OrderedMap` |
| `==`, `!=` | The same entries in the same order |

- Finding, adding and changing a key take constant time. Removing a key, `pop_first` and the `move_to` methods shift the entries after it, so they take time proportional to the size.
- `for (auto: [k, v] in m)` gives each entry as a `Pair<K, V>&`, so values can be changed in the loop. `m.backwards()` loops from the newest entry.
- Adding a key can move the entries in memory, so a pointer from `find` or a reference from `m[key]` is only good until the next key is added.

`OrderedSet<T>` keeps values in the order they were first added and ignores repeats:

```walnut
import module.collections

function main() -> int {
    std::collections::OrderedSet<int>: seen{5, 1, 5, 3, 1};
    std::collections::OrderedSet<int>: other{3, 9};
    bool: fresh = seen.insert(7);
    auto: both = seen.intersect_with(other);
    auto: all = seen.union_with(other);
    return 0;
} end function main
```

Here `seen` holds `5 1 3 7` in that order, `fresh` is `true`, `both` holds `3`, and `all` holds `5 1 3 7 9`. It has `insert`, `contains`, `index_of`, `s[i]` (the value at position `i`), `remove`, `pop_last`, `clear`, `to_vector`, `union_with`, `intersect_with`, `except`, `is_subset_of`, and `==` (the same values, in any order).

## Counter

`Counter<T>` counts how many times each value was seen, like Python's `collections.Counter`. It is an `OrderedMap<T, unsigned long int>` underneath, so ties in `most_common` keep the order the values were first seen in.

```walnut
import module.collections
import module.io

using std::collections::Counter;

function main() -> int {
    Counter<char>: letters = Counter<char>::of("mississippi");
    for (auto: [c, n] in letters.most_common(2)) {
        std::io::print(c, ":", n, " ");
    }
    std::io::println();
    Counter<string>: votes("ann", "bob", "ann");
    votes.add("cy", 5);
    votes.subtract("ann");
    std::io::println(votes.count("ann"), " ", votes["zed"], " ", votes.total(), " ", votes.most_common(1)[0].first);
    return 0;
} end function main
```

This prints `i:4 s:4` and then `1 0 7 cy`.

| Method | Does |
|---|---|
| `Counter<T>: c;`, `Counter<T>: c(a, b, ...)`, `Counter<T>::of(items)` | An empty counter, one that counts the given values, or one that counts everything in an [`iterable`](../../documentation.md#iterable-parameters) such as a string, array or container |
| `add(x)`, `add(x, n)`, `add_all(items)` | Count `x` once or `n` times, or everything in `items`; `add` gives the new count |
| `subtract(x)`, `subtract(x, n)` | Take one or `n` away; a count stops at zero, because counts are unsigned |
| `set(x, n)` | Set a count |
| `count(x)`, `c[x]` | The count, `0` for a value never seen; neither adds `x` |
| `contains(x)`, `remove(x)`, `clear()` | Check for, forget, or forget every value |
| `size()`, `total()` | How many different values, and the sum of all counts |
| `most_common()`, `most_common(n)`, `least_common(n)` | `Vector<Pair<T, unsigned long int>>` sorted by count |
| `elements()` | A `Vector<T>` with each value repeated as many times as its count |
| `keys()` | The values seen, in first-seen order |
| `drop_zeros()` | Remove values whose count is zero or less; gives how many were removed |
| `merge(other)` | Add another counter's counts to this one |
| `==`, `!=` | The same values with the same counts |

Looping over a counter gives a `const Pair<T, unsigned long int>&` for each value, in first-seen order.

## DefaultMap

`DefaultMap<K, V>` is an `UnorderedMap` whose `m[key]` makes a value for a key that isn't there yet, like Python's `defaultdict`. By default the new value is `V()`; a function or a fixed value can be given instead:

```walnut
import module.collections
import module.io

using std::collections::DefaultMap;
using std::collections::Vector;

function main() -> int {
    DefaultMap<string, Vector<int>>: groups;
    for (int: n in {1, 2, 3, 4, 6}) {
        groups[n % 2 == 0 ? "even" : "odd"].push_back(n);
    }
    DefaultMap<string, int>: scores(100);
    scores["ann"] += 5;
    DefaultMap<string, string>: labels([]() -> string { return "unnamed"; });
    std::io::println(groups["even"].size(), " ", groups["odd"].size(), " ", scores["ann"], " ", scores["bob"], " ", labels["x"]);
    return 0;
} end function main
```

This prints `3 2 105 100 unnamed`.

It has `m[key]`, `at(key)`, `get(key, fallback)`, `find(key)`, `set`, `contains`, `remove`, `clear`, `keys()` and `values()`. Only `m[key]` adds missing keys; `get`, `find`, `contains` and `at` never do. Loops visit the entries in no particular order, the same as [`UnorderedMap`](#unorderedmap).

## Map and Set

`Map<K, V>` and `Set<T>` keep their keys sorted with `<`, like C++'s `std::map` and `std::set`, and loops visit them from smallest to largest. They are red-black trees: finding, adding and removing a key each take time proportional to the logarithm of the size, however large the map grows. Each key lives in its own node, so adding and removing keys never moves the others: a pointer from `find` or a reference from `m[key]` stays good until that key is removed.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::Map<string, int>: stock;
    stock["pear"] = 3;
    stock["apple"] = 1;
    stock["fig"] = 2;
    for (auto: [name, count] in stock) {
        std::io::print(name, "=", count, " ");
    }
    std::io::println();

    std::collections::Set<int>: s{5, 1, 4, 1};
    int: smallest = s[0];
    unsigned long int: place = s.index_of(5);
    int: after = *s.upper_bound(1);
    return 0;
} end function main
```

This prints `apple=1 fig=2 pear=3`. `smallest` is `1`, `place` is `2` (`5` is the third smallest) and `after` is `4`.

- `Map` has the same methods as `UnorderedMap`, plus `first()` and `last()` for the entries with the smallest and largest keys, and `entry_at(i)` for the entry with the `i`th smallest key.
- `Set` has `insert`, `contains`, `remove`, `clear`, `to_vector()`, `first()`, `last()`, `s[i]` for the `i`th smallest value, and `index_of(value)` for where a value is in that order (`undefined` if it's missing). `s[i]` and `index_of` also take logarithmic time.
- Both have `lower_bound(key)`, an iterator to the first key that isn't less than `key`, and `upper_bound(key)`, the first key greater than `key`. Either one equals `end()` when there is no such key; `*it` gives the entry, and `++it` moves to the next one.

**Choosing between a tree and a hash table.** `UnorderedMap` finds a key in constant time and is usually the fastest map when the order of the keys doesn't matter. Use `Map` when you need the keys in order, the smallest or largest key, or the nearest key to a value. Compared with keeping the keys in a sorted array, the tree is much faster at adding and removing keys once there are more than a few hundred of them, and about as fast at finding them, but looping over it is slower, because each step follows a pointer to a different node.

## TrieMap and Trie

`TrieMap<V>` maps strings to values and `Trie` holds a set of strings. Both are a tree of letters where words that start the same way share the same branch, so they can answer questions about prefixes quickly: every word starting with `"ve"`, how many there are, how far a prefix can be completed, or which words are close to a misspelled one. `TrieSet` is another name for `Trie`.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::TrieMap<int>: words;
    words.insert("vector", 1);
    words.insert("vec", 2);
    words["value"] = 3;

    std::collections::Vector<string>: ve = words.keys_with_prefix("ve");
    unsigned long int: count = words.count_prefix("v");
    string: rest = words.complete("vect");
    unsigned long int: longest = words.longest_prefix_of("values!");
    std::collections::Vector<string>: guesses = words.nearest("vectr", 2);

    std::collections::Trie: names = std::collections::Trie::ignoring_case();
    names.insert("Vector");
    bool: found = names.contains("VECTOR");
    return 0;
} end function main
```

Here `ve` is `{"vec", "vector"}`, `count` is `3`, `rest` is `"vector"` (the only way to go on), `longest` is `5` (`"value"` is the longest key `"values!"` starts with), `guesses` is `{"vector", "vec"}` (closest first) and `found` is `true`.

| `TrieMap<V>` method | Does |
|---|---|
| `m[key]` | The value for `key`, adding `V()` first if the key is new |
| `at(key)` | The value for `key`; throws a `std::errors::collection_error` if it's missing |
| `get(key, fallback)` | The value for `key`, or `fallback` if it's missing |
| `find(key)` | A pointer to the value, or `nullptr` if it's missing |
| `insert(key, value)` | Add the key only if it's new; `true` if it was added |
| `set(key, value)` | Add the key or replace its value; `true` if it was added |
| `contains(key)`, `remove(key)` | Check for, or remove, a key |
| `has_prefix(prefix)` | Whether any key starts with `prefix` |
| `count_prefix(prefix)` | How many keys start with `prefix`, without visiting them |
| `keys_with_prefix(prefix)`, `keys_with_prefix(prefix, limit)` | Those keys in order, at most `limit` of them |
| `values_with_prefix(prefix)`, `values_with_prefix(prefix, limit)` | Their values, in the same order |
| `entries_with_prefix(prefix)` | Both, as a `Vector<Pair<string, V>>` |
| `keys()` | Every key, in order |
| `complete(prefix)` | `prefix` plus as much as every key starting with it shares, like a shell's Tab |
| `longest_prefix_of(text)` | The length of the longest key `text` starts with, or `-1` if none does |
| `nearest(word, max_distance)`, `nearest(word, max_distance, limit)` | Keys within `max_distance` edits (adding, removing or changing a letter) of `word`, closest first; at most `limit`, 10 by default |
| `nearest_distances(word, max_distance, limit)` | How many edits away each of those keys is |

`Trie` has the same without values: `insert(word)`, `contains`, `remove`, `has_prefix`, `count_prefix`, `with_prefix(prefix)` (and with a `limit`), `words()`, `complete`, `longest_prefix_of`, `nearest` and `nearest_distances`. It can also be made from a list of words: `std::collections::Trie: fruit("apple", "apply", "banana");`.

- `TrieMap<V>(true)`, `Trie(true)` and `ignoring_case()` make a trie that ignores the case of `A` to `Z`: `"Vector"`, `"vector"` and `"VECTOR"` are one key, stored and returned in lowercase. `ignores_case()` tells which kind a trie is.
- Keys are bytes, so UTF-8 works as it is. Keys come back in byte order, which is alphabetical for ASCII.
- Finding, adding and removing a key take time proportional to the key's length, not to how many keys there are. Listing the keys with a prefix costs the length of the prefix plus what's listed.
- A pointer from `find` or a reference from `m[key]` stays good until that key is removed.

## Cache

`Cache<K, V>` is a map with a size limit. When it's full, adding a key forgets the entry that was used least recently, so the cache keeps what a program keeps asking for. Use it for results that are expensive to make and likely to be asked for again: loaded files, rendered images, parsed documents, answers from a server. For values that should be made on first use by a loader, rebuilt when a version changes, or evicted by how long they take to make, see `LazyCache` in [cache](cache.md).

```walnut
import module.collections

function slow_square(const int&: n) -> int {
    return n * n;
} end function slow_square

function main() -> int {
    std::collections::Cache<string, int>: lengths(2);
    lengths.put("a", 1);
    lengths.put("b", 2);
    lengths.find("a");
    lengths.put("c", 3);
    bool: kept = lengths.contains("a");
    bool: forgot = !lengths.contains("b");

    std::collections::Cache<int, int>: squares(100);
    int: first = squares.get_or_compute(12, slow_square);
    int: again = squares.get_or_compute(12, slow_square);
    double: rate = squares.hit_rate();
    return 0;
} end function main
```

Here `kept` and `forgot` are both `true`: `find("a")` made `"a"` the most recently used, so adding `"c"` forgot `"b"`. `first` and `again` are `144`; `slow_square` ran once, and `rate` is `0.5` (one miss, then one hit).

| Method | Does |
|---|---|
| `Cache<K, V>()`, `Cache<K, V>(capacity)` | A cache that holds up to `capacity` entries (256 by default); `0` or less means no limit |
| `put(key, value)` | Add the key or replace its value, and make it the most recently used |
| `find(key)` | A pointer to the value (making it the most recently used), or `nullptr`; counts a hit or a miss |
| `get(key, fallback)` | The value, or `fallback` if it's missing; counts a hit or a miss |
| `get_or_compute(key, make)` | The value; if it's missing, `make(key)` makes it and it's added |
| `get_or_add(key, make)` | The same, with a `make()` that takes no arguments |
| `peek(key)` | A pointer to the value without counting or changing the order, or `nullptr` |
| `contains(key)` | Whether the key is there, without counting or changing the order |
| `remove(key)`, `clear()` | Forget one key, or all of them |
| `capacity()`, `set_capacity(n)` | The limit; lowering it forgets the least recently used entries right away |
| `hits()`, `misses()`, `hit_rate()` | How often a lookup found its key |
| `evictions()` | How many entries were forgotten to make room |
| `reset_stats()` | Set the hit, miss and eviction counts back to `0` |
| `keys()`, `values()` | Everything in the cache, most recently used first |

- Keys need `==` and [`hash_of`](#hashing), as for `UnorderedMap`. Looking up, adding and forgetting a key each take constant time.
- A pointer from `find` or `peek`, or a reference from `get_or_compute`, is only good until the next key is added, because adding can forget that entry or move the values.

## Pair

`Pair<A, B>` holds `first` and `second`. It has `==` and `!=`, and works with structured bindings: `auto: [a, b] = p;`.

```walnut
import module.collections

function main() -> int {
    std::collections::Pair<string, int>: p("age", 30);
    auto: [label, value] = p;
    return 0;
} end function main
```

## Tuple

`Tuple<Ts...>` holds one value of each of its types, in order, in `items`. `items[0]` is the first value, `items[1]` the second, and so on; the index has to be a constant, because each value can have a different type. `size()` (or `countof(t.items)`) is the number of values.

```walnut
import module.collections
import module.io

using std::collections::Tuple;
using std::collections::make_tuple;

function main() -> int {
    Tuple<string, int, bool>: t{"age", 30, true};
    t.items[1] += 1;
    auto: [label, value, flag] = t;
    auto: u = make_tuple("age", 31, true);
    std::io::println(label, " ", t.items[1], " ", t.size(), " ", t == u);
    return 0;
} end function main
```

This prints `age 31 3 1`.

- A tuple is made with braces, `Tuple<A, B>: t{a, b};`, or with `make_tuple(a, b)`, which works out the types from the values.
- It has `==` and `!=`, and works with structured bindings: `auto: [a, b, c] = t;`.
- `Tuple<>` is allowed and holds nothing.
- A function can take any tuple with `template <typename... Ts> function f(const Tuple<Ts...>&: t)`.

## Bitset

A `Bitset<N>` holds `N` bits, numbered from `0`, packed 64 to a word. Each bit is on or off. It doesn't grow; `N` is part of the type. For a set of an enum's values, [`std::Flags<E>`](core.md#stdflags) names the bits instead.

```walnut
import module.collections
import module.io

using std::collections::Bitset;

function main() -> int {
    Bitset<10>: b = Bitset<10>(1, 3, 9);
    b.toggle(4);
    b.set(3, false);
    bool: on = b[4];
    Bitset<10>: c = Bitset<10>::from_string("1000010010");
    bool: same = b == c;
    for (long int: i in b) {
        std::io::println(i);
    }
    std::io::println(b.to_string(), " ", (b << 2).to_string(), " ", b.count());
    return 0;
} end function main
```

Here `on` and `same` are `true`, the loop prints `1`, `4` and `9`, and the last line prints `1000010010 0001001000 3`.

| Member | Does |
|---|---|
| `Bitset<N>()`, `Bitset<N>(i...)` | All bits off, or the bits given on |
| `Bitset<N>::from_string(s)` | Bits from a string of `0`s and `1`s, written with bit 0 last, like a binary number. Another character, or a `1` past bit `N - 1`, throws `collection_error` |
| `Bitset<N>::from_mask(m)` | The low 64 bits from an unsigned integer |
| `size()` | `N` |
| `test(i)`, `b[i]`, `is_on(i)`, `is_off(i)` | Whether bit `i` is on or off |
| `set(i)`, `set(i, on)`, `clear(i)`, `toggle(i)` | Turn one bit on, on or off, off, or the other way |
| `set_all()`, `clear_all()`, `toggle_all()` | The same for every bit |
| `count()`, `empty()`, `full()` | How many bits are on, whether none are, whether all are |
| `has_any(other)`, `has_all(other)`, `has_none(other)`, `includes(other)`, `is_subset_of(other)` | Comparisons with another `Bitset<N>` |
| `find_first()`, `find_next(i)` | The first bit that is on, or the first after `i`. `N` if there isn't one |
| `for (unsigned long int: i in b)` | Goes through the bits that are on, lowest first |
| `to_string()`, `to_mask()` | The bits as `0`s and `1`s with bit 0 last, or as a 64-bit unsigned integer (throws if a bit at 64 or above is on) |
| `\|`, `&`, `^`, `-`, `~`, `<<`, `>>` | Union, common bits, bits in exactly one, bits of the left without the right, every bit flipped, and shifts that drop bits pushed past either end |
| `\|=`, `&=`, `^=`, `-=`, `<<=`, `>>=`, `==`, `!=` | The same, changing the left side, and comparing |

- An index below 0 or at `N` or above throws `std::errors::collection_error`, the same as the other containers.
- `set`, `clear`, `toggle` and the `_all` methods return the bitset, so calls chain: `b.set(1).set(5)`.

## Searching, sorting and more

`Vector`, `DynamicArray` and `SmallVector` have these methods on top of their own. They are built on the [algorithms](algorithms.md) library, which has the same operations for any range. A `comp` is a [`std::Compare<T>`](core.md#function-types-and-comparators), which takes two elements and is `true` when the first goes before the second; a `pred` is a `std::Predicate<T>`, which takes one element and gives a `bool`; and a `key` is a `std::Transform<T, K>`, which turns an element into something to sort by. Any lambda or function with those parameters and result fits, whether it takes its elements by value (`int: a`) or by `const` reference (`const int&: a`), and so do the ready-made comparators such as `std::greater_than<int>`.

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: v{8, 3, 5, 3, 9, 1};
    v.sort([](int: a, int: b) -> bool { return a > b; });
    v.sort();
    unsigned long int: slot = v.insert_sorted(4);
    unsigned long int: big = v.count_if([](int: x) -> bool { return x > 4; });
    unsigned long int: dropped = v.remove_if([](int: x) -> bool { return x % 2 == 0; });
    unsigned long int: repeats = v.unique();
    auto: words = v.map([](int: x) -> string { return std::core::to_string(x); });
    int: total = v.sum();
    return 0;
} end function main
```

Here `slot` is `3`, `big` is `3`, `dropped` is `2` (the `4` and the `8`), `repeats` is `1`, `v` ends as `1 3 5 9`, `words` is a `Vector<string>` holding `"1" "3" "5" "9"`, and `total` is `18`.

**Sorting**

| Method | Does |
|---|---|
| `sort()`, `sort(comp)` | Sorts, smallest first or by `comp`. `sort()` picks the fastest method for the element type, such as radix sort for numbers (see [How sort chooses](algorithms.md#how-sort-chooses)) |
| `sort_descending()` | Sorts largest first |
| `sort_by(key)`, `stable_sort_by(key)` | Sorts by `key(element)`, working out each key once; equal keys keep their order |
| `sort_by_descending(key)` | Sorts by `key(element)`, largest first |
| `stable_sort()`, `stable_sort(comp)` | Sorts, keeping equal elements in their order |
| `heap_sort()`, `quick_sort()`, `merge_sort()`, `insertion_sort()`, `selection_sort()`, `bubble_sort()`, `shell_sort()` | Sorts with the named algorithm |
| `counting_sort()`, `counting_sort(true)`, `radix_sort()` | Sorts integers or characters without comparing them; `true` sorts largest first |
| `partial_sort(n)` | Puts the `n` smallest elements, in order, at the front |
| `nth_element(i)` | Puts the element that belongs at `i` there, smaller ones before and larger ones after |
| `is_sorted()`, `is_sorted(comp)` | Whether it is in order |
| `is_sorted_descending()` | Whether it is in order from largest to smallest |
| `known_sorted()`, `known_sorted_descending()` | Whether the container already knows it is in order, without looking at the elements (see [Known order](#known-order)) |
| `forget_sorted()` | Makes the container forget its order |
| `sorted()`, `sorted(comp)`, `reversed()` | A sorted or reversed copy |
| `shuffle()` | Random order |
| `rotate_left(n)`, `rotate_right(n)` | Rotates by `n` places (`1` if left out) |
| `partition(pred)`, `stable_partition(pred)` | Moves the elements passing `pred` to the front; gives how many there are |

**Searching**

| Method | Gives |
|---|---|
| `binary_search(value)` | Whether a sorted container has `value` |
| `lower_bound(value)`, `upper_bound(value)` | The first and last index where `value` could go in a sorted container |
| `binary_find(value)` | The index of `value` in a sorted container, or `std::npos` |
| `find_if(pred)`, `find_last(value)`, `find_last_if(pred)` | The index of a match, or `std::npos` |
| `find_all(value)` | A `Vector<unsigned long int>` of every index holding `value` |
| `count(value)`, `count_if(pred)` | How many match |
| `contains_if(pred)`, `all_of(pred)`, `any_of(pred)`, `none_of(pred)` | `bool` |
| `min()`, `max()`, `min_index()`, `max_index()` | The smallest or largest element, or its index (`std::npos` when empty) |
| `starts_with(other)`, `ends_with(other)` | Whether it begins or ends with the elements of another container of the same kind |

**Changing and building**

| Method | Does |
|---|---|
| `insert_sorted(value)`, `insert_sorted(value, comp)` | Inserts into a sorted container, keeping it sorted; gives the index |
| `append(value)`, `prepend(value)` | Adds at the end or the front |
| `append_n(n, value)`, `insert_n(i, n, value)` | Adds `n` copies |
| `insert_all(i, other)` | Inserts all of another container of the same kind before `i` |
| `insert_unordered(i, value)` | Puts `value` at `i` and moves the old element there to the end, which is faster than `insert` |
| `remove_at(i)` | Removes the element at `i` and gives it back (the same as `erase`) |
| `remove_unordered(i)`, `swap_remove(i)`, `erase_unordered(i)`, `remove_at_unordered(i)`, `take_at_unordered(i)` | Removes the element at `i` by moving the last element into its place, and gives it back |
| `remove_first_unordered(value)` | Removes the first element equal to `value` the same way; gives whether there was one |
| `remove_all_unordered(value)` | Removes every element equal to `value`, filling each gap from the end; gives how many |
| `remove_if_unordered(pred)`, `retain_if_unordered(pred)` | Removes the elements that pass, or that fail, `pred`, filling each gap from the end; gives how many were removed |
| `remove_range_unordered(start, stop)` | Removes the elements from `start` up to (not including) `stop`, filling the gap with elements from the end |
| `take_front_unordered()`, `pop_front_unordered()` | `DynamicArray` only: removes the first element by moving the last into its place, and gives it back |
| `remove_first(value)` | Removes the first element equal to `value`; gives whether there was one |
| `remove_if(pred)`, `retain_if(pred)` | Removes the elements that pass, or that fail, `pred`; gives how many were removed |
| `unique()` | Removes repeats that are next to each other; gives how many |
| `deduplicate()` | Removes every repeat, keeping the first of each value; gives how many |
| `distinct()` | A copy with every repeat removed |
| `replace(old_value, new_value)`, `replace_if(pred, value)` | Replaces matches; gives how many |
| `transform(func)` | Replaces each element `x` with `func(x)` |
| `for_each(func)`, `for_each_indexed(func)` | Calls `func(x)`, or `func(index, x)` with an `unsigned long int` index, for each element; `x` is a reference, so `func` can change it |
| `swap_items(i, j)` | Swaps two elements |
| `filter(pred)` | A copy holding the elements that pass `pred` |
| `map(func)` | A `Vector` of `func(x)` for each element |
| `take(n)`, `skip(n)`, `slice(start, stop)` | A copy of the first `n`, all but the first `n`, or the elements from `start` up to `stop` |
| `v[start:stop]`, `v[start:stop:step]` | `Vector`, `DynamicArray` and `SmallVector`: a copy of part of it, with Python's rules for negative positions, steps and leaving parts out. See [Slices](../../documentation.md#slices) |
| `sliced(start, stop, step, has_start, has_stop)` | What a slice calls. `has_start` and `has_stop` say whether `start` and `stop` were written; a `step` of `0` throws a `collection_error` |
| `sum()` | All the elements added with `+` (`T()` when empty) |
| `accumulate(init, op)` | `op(op(init, a), b)` and so on |
| `where(...)` | A [WhereQuery](#wherequery) over the matching elements |

`LinkedList` and `Deque` have the methods that don't need random access: `count`, `count_if`, `find_if`, `contains_if`, `all_of`, `any_of`, `none_of`, `for_each`, `transform`, `sort`, `stable_sort`, `is_sorted`, `min`, `max`, `to_vector` and `where`.

### Known order

`Vector`, `DynamicArray` and `SmallVector` remember when they are in order, so `is_sorted()` can answer without reading the elements, and `known_sorted()` gives what they remember.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::Vector<int>: v{4, 1, 3};
    bool: before = v.known_sorted();
    v.sort();
    bool: after = v.known_sorted();
    v.push_back(9);
    bool: still = v.is_sorted();
    v[0] = 100;
    bool: changed = v.known_sorted();
    std::io::println(before, " ", after, " ", still, " ", changed);
    return 0;
} end function main
```

This prints `0 1 1 0`: sorting sets the flag, adding `9` at the end keeps it because `9` is not smaller than the last element, and writing through `v[0]` clears it.

- An empty container knows it is in order both ways. One made from items (`Vector<int>: v{4, 1, 3}`) or with a size and value starts unknown, and a copy keeps the original's order.
- `sort()`, `stable_sort()`, `radix_sort()`, `counting_sort()`, `heap_sort()`, `quick_sort()`, `merge_sort()`, `insertion_sort()`, `selection_sort()`, `bubble_sort()` and `shell_sort()` set it to smallest first, and `sort_descending()` and `counting_sort(true)` to largest first. A sort with a `comp` or a `key` doesn't set it, since that order is a different one.
- `is_sorted()` and `is_sorted_descending()` remember a `true` answer.
- `push_back` keeps the order when the new element doesn't break it, and `DynamicArray`'s `push_front` does the same at the front. `insert_sorted(value)` keeps it smallest first.
- Removing elements (`pop_back`, `remove_at`, `erase`, `truncate`, a smaller `resize`, and `pop_front` on a `DynamicArray`) keeps it, `clear()` and `DynamicArray`'s `fill(value)` make it known both ways, and `reverse()` turns smallest first into largest first.
- Everything else that can change an element clears it: `v[i]` on a container that isn't `const`, `data()`, `begin()` and `end()` that aren't `const`, `insert`, `assign`, a bigger `resize`, and a `for` loop whose variable is a non-`const` reference. Reading through a `const` container, or a loop whose variable is a copy or a `const` reference, keeps it.
- Writing through a pointer, iterator, reference or `Span` taken before the container was sorted isn't seen. Call `forget_sorted()` after writing that way.
- The flag lives in the object itself, so threads can call `is_sorted()` on the same `const` container at once.

## WhereQuery

`where(...)` picks out some of a container's elements and gives a `WhereQuery`, which remembers which positions were picked. A query can be narrowed further, read, or used to change or remove just those elements. It is a port of Fizmo's `where` proxy, and works on `Vector`, `DynamicArray`, `SmallVector`, `LinkedList` and `Deque`, and on `string` and `text` through the [strings](strings.md#wherequery-on-strings) library.

```walnut
import module.collections

function main() -> int {
    std::collections::Vector<int>: v{5, 12, 7, 30, 2, 18};
    auto: big = v.where([](int: x) -> bool { return x > 6; });
    unsigned long int: how_many = big.count();
    unsigned long int: first = big.first_index();
    int: largest = big.max_value();
    big.where([](int: x) -> bool { return x % 2 == 0; }).transform([](int: x) -> int { return x / 2; });
    unsigned long int: gone = v.where(2).remove();
    return 0;
} end function main
```

Here `how_many` is `4` (`12 7 30 18`), `first` is `1`, `largest` is `30`, the even ones among them were halved, `gone` is `1`, and `v` ends as `5 6 7 15 9`.

- `v.where(pred)` picks the elements that pass `pred`, and `v.where(value)` those equal to `value`. `v.where_indices(list)` picks given positions, and `v.all()` picks everything.
- A query refers to its container, so it must not outlive it, and adding or removing elements in the container another way leaves the query's positions out of date.

**Narrowing**, each giving a new query: `where(pred)`, `where(value)`, `where_not(pred)`, `where_indexed(pred)` (with `pred(index, x)`), `first(n)`, `take(n)`, `last(n)`, `skip(n)`, `skip_last(n)`, `slice(a, b)` (by position in the query), `range(lo, hi)` (by index in the container), `step(n)`, `even()`, `odd()`, `invert()` (everything not picked), `or_where(pred)`, `union_with(q)`, `intersect_with(q)` and `except(q)`.

**Reading**: `count()`, `size()`, `empty()`, `index(k)` and `indices()` (positions in the container), `first_index()` and `last_index()` (`std::npos` when empty), `contains_index(i)`, `q[k]`, `at(k)`, `first_value()`, `last_value()`, `values()` (a container of the same kind), `to_vector()`, `count_if(pred)`, `all_of(pred)`, `any_of(pred)`, `none_of(pred)`, `sum()`, `min_index()`, `max_index()`, `min_value()`, `max_value()` and `map(func)`.

**Changing** the picked elements in their places: `for_each(func)`, `for_each_indexed(func)`, `transform(func)`, `replace(value)`, `fill(value)`, `sort()`, `sort(comp)`, `sort_descending()`, `stable_sort()`, `sort_by(key)`, `sort_by_descending(key)`, `reverse()`, `rotate_left(n)`, `rotate_right(n)` and `shuffle()`. Sorting a query sorts only the picked elements, among the positions they already have.

**Removing and moving**: `remove()` takes the picked elements out of the container and gives how many; `pop()` and `extract()` do the same and give back a container of them; `copy_to(dest)` and `move_to(dest)` add them to the end of another container; `insert_before(value)` and `insert_after(value)` put `value` next to each one.

## Hashing

`UnorderedMap` and `UnorderedSet` find keys with `std::collections::hash_of(value)`, which gives an `unsigned long int`:

- integers, `bool`, `char` and enums hash their value;
- `string` and `text` hash their characters;
- floats hash their written form;
- pointers hash their address;
- a `Pair` combines its two halves;
- a class or struct uses its own `hash()` method.

Hashes use the whole range of `unsigned long int`, so arithmetic on them would overflow to `inf`. `std::collections::hash_combine(a, b)` joins two hashes into one, wrapping around the way hash functions expect, and is what `Pair` uses.

So a type of your own can be a key once it has `==` and a `hash()` method:

```walnut
import module.collections

struct Cell {
    int: row;
    int: col;
    operator(==) function(const Cell&: o) const -> bool {
        return row == o.row && col == o.col;
    }
    function hash() const -> unsigned long int {
        return std::collections::hash_combine(std::collections::hash_of(row), std::collections::hash_of(col));
    } end function hash
} end struct Cell

function main() -> int {
    std::collections::UnorderedMap<Cell, string>: board;
    board[Cell{1, 2}] = "x";
    bool: taken = board.contains(Cell{1, 2});
    return 0;
} end function main
```

Here `taken` is `true`.

## Errors

Mistakes that can only be found while the program runs throw a `std::errors::collection_error`. Its `what()` (or its `message` field) says what happened:

- an index out of range: `index 9 is out of range for a collection of size 3`;
- taking an element from an empty container: `pop() on an empty collection`;
- `at(key)` on a map without that key: `the key isn't in the map`;
- `at(key)` on a `TrieMap` without that key: `"key" isn't in the trie`.

```walnut
import module.collections
import module.io

function main() -> int {
    std::collections::Vector<int>: v{1, 2, 3};
    try {
        int: x = v[9];
    } catch (const std::errors::collection_error&: e) {
        std::io::println("problem: ", e.what());
    }
    return 0;
} end function main
```

## What the element type needs

- Every container needs to be able to create its element type without arguments (`T()`) and to assign it, because it sets aside space for elements before they are filled in.
- `find`, `contains`, `remove` and `==` need `==` on the element type.
- `sort`, `PriorityQueue`, `Map` and `Set` need `<`. `sort` uses C++'s `std::sort` for numbers, `bool`, `char`, enums and strings, and a Walnut introsort, built on the class's own `<`, for classes.
- `UnorderedMap`, `UnorderedSet`, `OrderedMap`, `OrderedSet`, `Counter`, `DefaultMap` and the keys of `Cache` need `==` and [`hash_of`](#hashing). The concept `std::collections::HashKey<T>` checks that `hash_of` works for `T`.
- `sum` needs `+`, and `counting_sort` and `radix_sort` need integers or chars.

A method that needs an operator has a `requires` line, so it's only checked when it's used: `Vector<Point>` works even if `Point` has no `<`, as long as `sort()` isn't called on it. Calling it anyway gives an error at your call, such as `constraints not satisfied for 'sort': std::traits::has_operator<less, Point> is not satisfied`. A container whose whole job needs an operator, such as `Map` without `<` or `UnorderedSet` without a hash, gives that error where you name the type.

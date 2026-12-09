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
        ++counts[w];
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
- Indexes are `unsigned long int` and start at `0`. `at(i)` is always checked: an index out of range throws a [`std::errors::collection_error`](#errors), and so does taking an element from an empty container.
- **`v[i]` on a `Vector`, `DynamicArray` or `SmallVector` is the fast, unsafe accessor**, like `operator[]` on a C++ `std::vector`. It doesn't check the index, it is `noexcept`, and the operators are marked `unsafe` inside the library's safe region. An index past the end is a bug: the program reads or writes memory that isn't part of the container. **`at(i)` is the safe accessor**: it always checks, and throws a `collection_error` you can catch.
- Building with [`--check-bounds`](../../documentation.md#safety-checks) turns on a check in `v[i]` too, for testing. Since `[]` is `noexcept`, a bad index can't be caught: it stops the program with the `.wal` line and exit code 70. The check is one comparison with the size, and in a loop like `for (unsigned long int: i = 0; i < n; ++i)` that only reads and writes `v[i]` (no calls besides `size()` and `empty()`), the compiler checks `n` against the size once before the loop instead of checking every `v[i]`, so a checked loop runs as fast as an unchecked one. `--check-bounds` on its own also doesn't record every line the program runs the way the other checks do.
- `[]` also takes a [hardware integer](../../documentation.md#hardware-numbers), such as `std::hardware_int`, which is used as it is. Indexing with a Walnut integer uses the `unsigned long int` version.
- Reading `v[i]` (adding it to something, copying it into a variable, comparing it, passing it by value or `const&`, returning it) never makes the container forget its [known order](#known-order); only writing through `v[i]` does.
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
    for (int: i = 0; i < 1000000; ++i) {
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
- reaching its elements through the collection itself (`v[i]`, `v.data()`, a `for` loop over `v`) while a parallel method is changing them. This one is only caught when the program is built with `--check-parallel` (part of `--checks`), because checking it on every `v[i]` would slow down every loop;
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
    ++ages["ann"];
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
    ++stock["pears"];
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
    ++t.items[1];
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
| `sort()`, `sort(comp)` | Sorts, smallest first or by `comp`, keeping equal elements in their order. `sort()` picks the fastest method for the element type, such as radix sort for numbers, and finishes early on sorted or nearly sorted data (see [How sort chooses](algorithms.md#how-sort-chooses)) |
| `sort_descending()` | Sorts largest first |
| `sort_unstable()`, `sort_unstable(comp)`, `sort_unstable_descending()`, `unstable_sort()` | Sorts without keeping equal elements in their order, at the same speed on every input |
| `auto_sort()`, `auto_sort(comp)`, `auto_sort_descending()` | The fastest sort: returns at once when the container knows it is sorted, uses any order already there, and may change the order of equal elements |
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
- Everything else that can change an element clears it: writing through `v[i]` (assigning to it, `+=`, `++`, binding it to a non-`const` reference), `data()`, `begin()` and `end()` that aren't `const`, `insert`, `assign`, a bigger `resize`, and a `for` loop whose variable is a non-`const` reference. Reading through a `const` container, or a loop whose variable is a copy or a `const` reference, keeps it.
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
- a class or struct uses its own `hash()` method, or `hash_code()` if it has that instead (through the [`std::core::hash`](core.md) hook).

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

## Reference

Every public name in `collections`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::collection_error` (class)

Thrown for an index out of range, an empty container where an element was needed, or a missing key.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `collection_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::collections`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `set_parallel_threads` | `(unsigned int: count)` | `void` | How many threads the `parallel_` methods use by default (0 means one per core) |
| `parallel_threads` | `()` | `unsigned long int` | How many threads the `parallel_` methods use by default |
| `make_tuple<Ts>` | `(Ts...: values)` | `Tuple<Ts...>` | A `Tuple` of the values |
| `hash_address<P>` | `(P: value)` | `unsigned long int` | A hash of a pointer's address |
| `hash_text` | `(string_view: s)` | `unsigned long int` | A hash of text |
| `hash_of<T>` | `(const T&: value)`<br>`(const Pair<A, B>&: p)` | `unsigned long int` | The hash an unordered map or set uses for a value |
| `HashKey<T>` (concept) | | `bool` | True for types that can be keys of unordered maps and sets |
| `hash_combine` | `(unsigned long int: a, unsigned long int: b)` | `unsigned long int` | Mixes another hash into a seed |
| `TrieSet` (type) | | `Trie` | The same as `Trie` |

### `std::collections::Pair<A, B>` (struct)

Two values: `first` and `second`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `first` (field) | | `A` | The first value |
| `second` (field) | | `B` | The second value |
| `Pair(...)` | `()`<br>`(const A&: a, const B&: b)` | — | Default values, or the two given |
| `operator==` | `(const Pair&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Pair&: other)` | `bool` | True when the two differ |

### `std::collections::Tuple<Ts>` (struct)

A fixed list of values of different types.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `size` | `()` | `unsigned long int` | How many values |

### `std::collections::WhereQuery<C, E>` (class)

A view of the elements that pass a test, to count, read or change in place.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `WhereQuery(...)` | `()`<br>`(C*: items, Vector<unsigned long int>&&: picked)` | — | An empty query |
| `matching` (static) | `(C&: items, std::Predicate<E>: pred)` | `WhereQuery` | A query of the elements that pass `pred` |
| `equal_to` (static) | `(C&: items, const E&: value)` | `WhereQuery` | A query of the elements equal to `value` |
| `at_indices` (static) | `(C&: items, const Vector<unsigned long int>&: picked)` | `WhereQuery` | A query of the elements at `indices` |
| `count` | `()` | `unsigned long int` | How many elements match |
| `size` | `()` | `unsigned long int` | How many elements match |
| `empty` | `()` | `bool` | Whether none match |
| `index` | `(unsigned long int: k)` | `unsigned long int` | The index of match `i` |
| `first_index` | `()` | `unsigned long int` | The index of the first match, or `std::npos` |
| `last_index` | `()` | `unsigned long int` | The index of the last match, or `std::npos` |
| `contains_index` | `(unsigned long int: i)` | `bool` | Whether the element at `index` matches |
| `indices` | `()` | `Vector<unsigned long int>` | Every matching index |
| `operator[]` | `(unsigned long int: k)` | `E` | Match `i` |
| `at` | `(unsigned long int: k)` | `E` | Match `i`, checked |
| `first_value` | `()` | `E` | The first match |
| `last_value` | `()` | `E` | The last match |
| `values` | `()` | `C` | Copies of the matches |
| `to_vector` | `()` | `Vector<E>` | Copies of the matches |
| `first` | `(unsigned long int: n = 1)` | `WhereQuery` | A query of the first `n` matches |
| `take` | `(unsigned long int: n)` | `WhereQuery` | A query of the first `n` matches |
| `last` | `(unsigned long int: n = 1)` | `WhereQuery` | A query of the last `n` matches |
| `skip` | `(unsigned long int: n)` | `WhereQuery` | A query without the first `n` matches |
| `skip_last` | `(unsigned long int: n)` | `WhereQuery` | A query without the last `n` matches |
| `slice` | `(unsigned long int: start, unsigned long int: stop)` | `WhereQuery` | A query of matches `start` to `stop` |
| `range` | `(unsigned long int: lo, unsigned long int: hi)` | `WhereQuery` | A query of the matches between two indexes |
| `step` | `(unsigned long int: n)` | `WhereQuery` | Every `n`th match |
| `even` | `()` | `WhereQuery` | The matches at even positions |
| `odd` | `()` | `WhereQuery` | The matches at odd positions |
| `where` | `(std::Predicate<E>: pred)`<br>`(const E&: value)` | `WhereQuery` | Also requiring `pred` |
| `where_not` | `(std::Predicate<E>: pred)` | `WhereQuery` | Also requiring `pred` to fail |
| `where_indexed` | `(function(unsigned long int, const E&) -> bool: pred)` | `WhereQuery` | Also requiring `pred(index, x)` |
| `invert` | `()` | `WhereQuery` | The elements that don't match |
| `union_with` | `(const WhereQuery&: other)` | `WhereQuery` | The elements in either query |
| `intersect_with` | `(const WhereQuery&: other)` | `WhereQuery` | The elements in both queries |
| `except` | `(const WhereQuery&: other)` | `WhereQuery` | The elements in this query but not `other` |
| `or_where` | `(std::Predicate<E>: pred)` | `WhereQuery` | Also taking the elements that pass `pred` |
| `count_if` | `(std::Predicate<E>: pred)` | `unsigned long int` | How many matches pass `pred` |
| `all_of` | `(std::Predicate<E>: pred)` | `bool` | Whether every match passes `pred` |
| `any_of` | `(std::Predicate<E>: pred)` | `bool` | Whether some match passes `pred` |
| `none_of` | `(std::Predicate<E>: pred)` | `bool` | Whether no match passes `pred` |
| `sum` | `()` | `E` | The matches added up |
| `min_index` | `()` | `unsigned long int` | The index of the smallest match |
| `max_index` | `()` | `unsigned long int` | The index of the largest match |
| `min_value` | `()` | `E` | The smallest match |
| `max_value` | `()` | `E` | The largest match |
| `for_each` | `(std::Action<E>: func)` | `WhereQuery&` | Calls `func` on each match, which it may change |
| `for_each_indexed` | `(function(unsigned long int, E&) -> void: func)` | `WhereQuery&` | Calls `func(index, x)` on each match |
| `transform` | `(std::Transform<E, E>: func)` | `WhereQuery&` | Replaces each match with `func(x)` |
| `map<U>` | `(std::Transform<E, U>: func)` | `Vector<U>` | A `Vector` of `func(x)` for each match |
| `replace` | `(const E&: value)` | `WhereQuery&` | Sets every match to `value` |
| `fill` | `(const E&: value)` | `WhereQuery&` | Sets every match to `value` |
| `remove` | `()` | `unsigned long int` | Removes the matches from the container; gives how many |
| `pop` | `()` | `C` | Removes the matches and gives them back |
| `extract` | `()` | `C` | Removes the matches and gives them back |
| `sort` | `(std::Compare<E>: comp)`<br>`()` | `WhereQuery&` | Sorts the matches among their own positions |
| `sort_descending` | `()` | `WhereQuery&` | Sorts the matches largest first |
| `stable_sort` | `(std::Compare<E>: comp)`<br>`()` | `WhereQuery&` | Sorts the matches, keeping equal ones in order |
| `sort_by<K>` | `(std::Transform<E, K>: key)` | `WhereQuery&` | Sorts the matches by `key(x)` |
| `sort_by_descending<K>` | `(std::Transform<E, K>: key)` | `WhereQuery&` | Sorts the matches by `key(x)`, largest first |
| `reverse` | `()` | `WhereQuery&` | Reverses the matches among their positions |
| `rotate_left` | `(unsigned long int: steps = 1)` | `WhereQuery&` | Rotates the matches towards the front |
| `rotate_right` | `(unsigned long int: steps = 1)` | `WhereQuery&` | Rotates the matches towards the back |
| `shuffle` | `()` | `WhereQuery&` | Shuffles the matches among their positions |
| `copy_to<Dest>` | `(Dest&: dest)` | `void` | Copies the matches onto the end of another container |
| `move_to<Dest>` | `(Dest&: dest)` | `void` | Moves the matches onto the end of another container |
| `insert_before` | `(const E&: value)` | `void` | Inserts `value` before each match |
| `insert_after` | `(const E&: value)` | `void` | Inserts `value` after each match |

### `std::collections::Vector<T>` (class)

A growable array.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Vector(...)` | `()`<br>`(T...: items)` | — | Empty, or from the given elements |
| `filled` (static) | `(unsigned long int: count, const T&: value)` | `Vector` | `n` copies of `value` |
| `size` | `()` | `unsigned long int` | How many elements |
| `capacity` | `()` | `unsigned long int` | How many elements fit before it has to grow |
| `empty` | `()` | `bool` | Whether it has no elements |
| `data` | `()` | `T*`<br>`const T*` | A pointer to the first element |
| `begin` | `()` | `T*`<br>`const T*` | The first element, for `for` loops |
| `end` | `()` | `T*`<br>`const T*` | Just past the last element |
| `rbegin` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator at the last element, going backwards |
| `rend` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator just before the first element |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<T, true>>`<br>`std::iterators::Range<std::iterators::Pointer<const T, true>>` | A range that walks from the back |
| `check_bounds` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `void` | Stops the program with an error if `index` is out of range |
| `operator[]` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `T&`<br>`const T&` | Element `index`, unchecked and fast. Use `at` for a checked read |
| `hardware_size` | `()` | `std::hardware_int64` | The size as a hardware integer |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `front` | `()` | `T&`<br>`const T&` | The first element |
| `back` | `()` | `T&`<br>`const T&` | The last element |
| `reserve` | `(unsigned long int: wanted)` | `void` | Makes room for `wanted` elements |
| `push_back` | `(const T&: value)`<br>`(T&&: value)` | `void` | Adds an element at the end |
| `emplace_back<Ts>` | `(Ts&&...: args)` | `T&` | Builds an element at the end from constructor arguments |
| `pop_back` | `()` | `T` | Removes and gives back the last element |
| `insert` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` in at `index` |
| `erase` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `resize` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: value)` | `void` | Changes the size, filling new elements with `T()` or `value` |
| `clear` | `()` | `void` | Removes every element |
| `shrink_to_fit` | `()` | `void` | Gives back unused capacity |
| `find` | `(const T&: value)` | `unsigned long int` | The index of the first element equal to `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `extend` | `(const Vector&: other)` | `void` | Adds every element of another vector |
| `reverse` | `()` | `void` | Reverses the order in place |
| `sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts smallest first (or by `comp`), keeping equal elements in order, picking the fastest method for the type |
| `sort_descending` | `()` | `void` | Sorts largest first |
| `sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, keeping equal keys in order |
| `sort_by_descending<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, largest first |
| `stable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts, keeping equal elements in order |
| `sort_unstable` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts without keeping equal elements in order, at the same speed on every input |
| `sort_unstable_descending` | `()` | `void` | Sorts largest first without keeping equal elements in order |
| `unstable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The same as `sort_unstable` |
| `auto_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The fastest sort: returns at once when known sorted, and uses any order already there |
| `auto_sort_descending` | `()` | `void` | The fastest sort, largest first |
| `stable_sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | The same as `sort_by` |
| `heap_sort` | `()` | `void` | Sorts with heapsort |
| `quick_sort` | `()` | `void` | Sorts with quicksort |
| `merge_sort` | `()` | `void` | Sorts with merge sort |
| `insertion_sort` | `()` | `void` | Sorts with insertion sort |
| `selection_sort` | `()` | `void` | Sorts with selection sort |
| `bubble_sort` | `()` | `void` | Sorts with bubble sort |
| `shell_sort` | `()` | `void` | Sorts with Shell sort |
| `counting_sort` | `(bool: descending = false)` | `void` | Sorts integers or characters by counting, largest first with `true` |
| `radix_sort` | `()` | `void` | Sorts integers digit by digit |
| `partial_sort` | `(unsigned long int: count)` | `void` | Puts the `count` smallest elements, in order, at the front |
| `nth_element` | `(unsigned long int: index)` | `void` | Puts the element that belongs at `index` there, smaller before and larger after |
| `is_sorted` | `()`<br>`(std::Compare<T>: comp)` | `bool` | Whether it's in order |
| `is_sorted_descending` | `()` | `bool` | Whether it's in order from largest to smallest |
| `known_sorted` | `()` | `bool` | Whether it already knows it's sorted, without looking |
| `known_sorted_descending` | `()` | `bool` | Whether it already knows it's sorted largest first |
| `forget_sorted` | `()` | `void` | Makes it forget its known order |
| `sorted` | `()`<br>`(std::Compare<T>: comp)` | `Vector` | A sorted copy |
| `reversed` | `()` | `Vector` | A reversed copy |
| `binary_search` | `(const T&: value)` | `bool` | Whether a sorted container has `value` |
| `lower_bound` | `(const T&: value)` | `unsigned long int` | The first index where `value` could go in a sorted container |
| `upper_bound` | `(const T&: value)` | `unsigned long int` | The last index where `value` could go |
| `binary_find` | `(const T&: value)` | `unsigned long int` | The index of `value` in a sorted container, or `std::npos` |
| `insert_sorted` | `(const T&: value)`<br>`(const T&: value, std::Compare<T>: comp)` | `unsigned long int` | Inserts into a sorted container, keeping it sorted; gives the index |
| `find_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the first element that passes `pred`, or `std::npos` |
| `find_last` | `(const T&: value)` | `unsigned long int` | The index of the last element equal to `value`, or `std::npos` |
| `find_last_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the last element that passes `pred`, or `std::npos` |
| `find_all` | `(const T&: value)` | `Vector<unsigned long int>` | Every index holding `value` |
| `count` | `(const T&: value)` | `unsigned long int` | How many elements equal `value` |
| `count_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | How many pass `pred` |
| `contains_if` | `(std::Predicate<T>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of` | `(std::Predicate<T>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of` | `(std::Predicate<T>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of` | `(std::Predicate<T>: pred)` | `bool` | Whether no element passes `pred` |
| `min_index` | `()` | `unsigned long int` | The index of the smallest element, or `std::npos` |
| `max_index` | `()` | `unsigned long int` | The index of the largest element, or `std::npos` |
| `min` | `()` | `T` | The smallest element |
| `max` | `()` | `T` | The largest element |
| `sum` | `()` | `T` | The elements added up |
| `accumulate<U>` | `(U: init, std::Combine<U, T>: op)` | `U` | `init` combined with every element by `op` |
| `for_each` | `(std::Action<T>: func)` | `void` | Calls `func` on every element, which it may change |
| `for_each_indexed` | `(function(unsigned long int, T&) -> void: func)` | `void` | Calls `func(index, element)` on every element |
| `transform` | `(std::Transform<T, T>: func)` | `void` | Replaces each element with `func(x)` |
| `map<U>` | `(std::Transform<T, U>: func)` | `Vector<U>` | A `Vector` of `func(x)` for each element |
| `filter` | `(std::Predicate<T>: pred)` | `Vector` | A copy with only the elements that pass `pred` |
| `remove_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Removes the elements that pass `pred`; gives how many |
| `retain_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Keeps only the elements that pass `pred`; gives how many were removed |
| `remove_at` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove_unordered` | `(unsigned long int: index)` | `T` | Removes element `index` by moving the last element into its place, and gives it back |
| `swap_remove` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `erase_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `take_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_first_unordered` | `(const T&: value)` | `bool` | Removes the first element equal to `value` by filling from the end; gives whether there was one |
| `remove_all_unordered` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`, filling from the end; gives how many |
| `remove_if_unordered` | `(std::Predicate<T>: drop)` | `unsigned long int` | Removes the elements that pass `drop`, filling from the end; gives how many |
| `retain_if_unordered` | `(std::Predicate<T>: keep)` | `unsigned long int` | Keeps the elements that pass `keep`, filling from the end; gives how many were removed |
| `remove_range_unordered` | `(unsigned long int: start, unsigned long int: stop)` | `void` | Removes a range by filling the hole from the end |
| `remove_first` | `(const T&: value)` | `bool` | Removes the first element equal to `value`; gives whether there was one |
| `unique` | `()` | `unsigned long int` | Removes repeats that are next to each other; gives how many |
| `deduplicate` | `()` | `unsigned long int` | Removes every repeat, keeping the first of each value; gives how many |
| `distinct` | `()` | `Vector` | A copy with every repeat removed |
| `replace` | `(const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value`; gives how many |
| `replace_if` | `(std::Predicate<T>: pred, const T&: new_value)` | `unsigned long int` | Replaces every element that passes `pred`; gives how many |
| `rotate_left` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the front by `steps` |
| `rotate_right` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the back by `steps` |
| `shuffle` | `()` | `void` | Puts the elements in a random order |
| `swap_items` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two elements |
| `partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | Moves the elements that pass `pred` to the front; gives how many |
| `stable_partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same, keeping each group's order |
| `append` | `(const T&: value)` | `void` | Adds an element at the end |
| `prepend` | `(const T&: value)` | `void` | Adds an element at the front |
| `insert_n` | `(unsigned long int: index, unsigned long int: count, const T&: value)` | `void` | Inserts `count` copies of `value` at `index` |
| `insert_all` | `(unsigned long int: index, const Vector&: items)` | `void` | Inserts every element of another container at `index` |
| `append_n` | `(unsigned long int: count, const T&: value)` | `void` | Adds `count` copies of `value` at the end |
| `insert_unordered` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` at `index` and moves the old element there to the end |
| `take` | `(unsigned long int: count)` | `Vector` | A copy of the first `count` elements |
| `skip` | `(unsigned long int: count)` | `Vector` | A copy without the first `count` elements |
| `slice` | `(unsigned long int: start, unsigned long int: stop)` | `Vector` | A copy of the elements from `start` up to `stop` |
| `sliced` | `(long int: start, long int: stop, long int: step, bool: has_start, bool: has_stop)` | `Vector` | What a `[start:stop:step]` slice calls; a `step` of 0 throws a `collection_error` |
| `starts_with` | `(const Vector&: prefix)` | `bool` | Whether it begins with another container's elements |
| `ends_with` | `(const Vector&: suffix)` | `bool` | Whether it ends with another container's elements |
| `where` | `(const T&: value)`<br>`(std::Predicate<T>: pred)` | `WhereQuery<Vector, T>` | A `WhereQuery` over the elements equal to `value` or passing `pred` |
| `where_indices` | `(const Vector<unsigned long int>&: indices)` | `WhereQuery<Vector, T>` | A `WhereQuery` over the elements at `indices` |
| `all` | `()` | `WhereQuery<Vector, T>` | A `WhereQuery` over every element |
| `parallel_for_each` | `(std::Action<T>: func, unsigned int: threads = 0u)` | `void` | `for_each` split over `threads` threads (0 means one per core) |
| `parallel_for_each_indexed` | `(function(unsigned long int, T&) -> void: func, unsigned int: threads = 0u)` | `void` | `for_each_indexed` split over threads |
| `parallel_transform` | `(std::Transform<T, T>: func, unsigned int: threads = 0u)` | `void` | `transform` split over threads |
| `parallel_count_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `count_if` split over threads |
| `parallel_find_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `find_if` split over threads |
| `parallel_any_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `any_of` split over threads |
| `parallel_all_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `all_of` split over threads |
| `parallel_none_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `none_of` split over threads |
| `parallel_reduce` | `(const T&: init, std::Combine<T, T>: combine, unsigned int: threads = 0u)` | `T` | The elements combined by `combine` from `init`, split over threads; `combine` must not care about order |
| `parallel_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `sort_unstable` split over threads |
| `parallel_stable_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `stable_sort` split over threads |
| `parallel_count` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `count` split over threads |
| `parallel_find` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `find` split over threads |
| `parallel_contains` | `(const T&: value, unsigned int: threads = 0u)` | `bool` | `contains` split over threads |
| `parallel_min_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `min_index` split over threads |
| `parallel_max_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `max_index` split over threads |
| `parallel_sum` | `(unsigned int: threads = 0u)` | `T` | `sum` split over threads |
| `parallel_min` | `(unsigned int: threads = 0u)` | `T` | `min` split over threads |
| `parallel_max` | `(unsigned int: threads = 0u)` | `T` | `max` split over threads |
| `swap` | `(Vector&: other)` | `void` | Exchanges contents with another |
| `operator==` | `(const Vector&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Vector&: other)` | `bool` | True when the two differ |

### `std::collections::Span<T>` (class)

A view of elements stored one after another, without owning them.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Span(...)` | `()`<br>`(T*: first, unsigned long int: count)`<br>`(Vector<T>&: v)` | — | An empty span, or one over elements |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it has none |
| `data` | `()` | `T*` | A pointer to the first |
| `begin` | `()` | `T*` | The first element |
| `end` | `()` | `T*` | Just past the last |
| `rbegin` | `()` | `std::iterators::Pointer<T, true>` | An iterator at the last element, going backwards |
| `rend` | `()` | `std::iterators::Pointer<T, true>` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<T, true>>` | A range that walks from the back |
| `operator[]` | `(unsigned long int: index)` | `T&` | Element `index` |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `subspan` | `(unsigned long int: offset, unsigned long int: count)` | `Span` | A span over `count` elements from `start` |
| `first` | `(unsigned long int: count)` | `Span` | A span over the first `count` |
| `last` | `(unsigned long int: count)` | `Span` | A span over the last `count` |
| `find` | `(const T&: value)` | `unsigned long int` | The index of `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `fill` | `(const T&: value)` | `void` | Sets every element |
| `sort` | `()` | `void` | Sorts the elements in place |

### `std::collections::DynamicArray<T>` (class)

Fizmo's growable array: `Vector`'s methods plus front operations, unordered removal and many extras.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `DynamicArray(...)` | `()`<br>`(unsigned long int: count)`<br>`(unsigned long int: count, const T&: value)` | — | Empty, `count` default elements, or `count` copies of `value` |
| `of` (static) | `(T...: items)` | `DynamicArray` | An array of the given elements |
| `size` | `()` | `unsigned long int` | How many elements |
| `capacity` | `()` | `unsigned long int` | How many elements fit before it has to grow |
| `empty` | `()` | `bool` | Whether it has no elements |
| `data` | `()` | `T*`<br>`const T*` | A pointer to the first element |
| `begin` | `()` | `T*`<br>`const T*` | The first element, for `for` loops |
| `end` | `()` | `T*`<br>`const T*` | Just past the last element |
| `rbegin` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator at the last element, going backwards |
| `rend` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator just before the first element |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<T, true>>`<br>`std::iterators::Range<std::iterators::Pointer<const T, true>>` | A range that walks from the back |
| `check_bounds` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `void` | Stops the program with an error if `index` is out of range |
| `operator[]` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `T&`<br>`const T&` | Element `index`, unchecked and fast. Use `at` for a checked read |
| `hardware_size` | `()` | `std::hardware_int64` | The size as a hardware integer |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `reserve` | `(unsigned long int: wanted)` | `void` | Makes room for `wanted` elements |
| `push_back` | `(const T&: value)`<br>`(T&&: value)` | `void` | Adds an element at the end |
| `emplace_back<Ts>` | `(Ts&&...: args)` | `T&` | Builds an element at the end from constructor arguments |
| `push_front` | `(const T&: value)` | `void` | Adds an element at the front |
| `pop_back` | `()` | `T` | Removes and gives back the last element |
| `pop_front` | `()` | `T` | Removes and gives back the first element |
| `insert` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` in at `index` |
| `erase` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `resize` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: value)` | `void` | Changes the size, filling new elements with `T()` or `value` |
| `fill` | `(const T&: value)` | `void` | Sets every element to `value` |
| `clear` | `()` | `void` | Removes every element |
| `shrink_to_fit` | `()` | `void` | Gives back unused capacity |
| `reverse` | `()` | `void` | Reverses the order in place |
| `find` | `(const T&: value)` | `unsigned long int` | The index of the first element equal to `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts smallest first (or by `comp`), keeping equal elements in order, picking the fastest method for the type |
| `as_span` | `()` | `Span<T>` | A `Span` over the elements |
| `sort_descending` | `()` | `void` | Sorts largest first |
| `sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, keeping equal keys in order |
| `sort_by_descending<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, largest first |
| `stable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts, keeping equal elements in order |
| `sort_unstable` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts without keeping equal elements in order, at the same speed on every input |
| `sort_unstable_descending` | `()` | `void` | Sorts largest first without keeping equal elements in order |
| `unstable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The same as `sort_unstable` |
| `auto_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The fastest sort: returns at once when known sorted, and uses any order already there |
| `auto_sort_descending` | `()` | `void` | The fastest sort, largest first |
| `stable_sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | The same as `sort_by` |
| `heap_sort` | `()` | `void` | Sorts with heapsort |
| `quick_sort` | `()` | `void` | Sorts with quicksort |
| `merge_sort` | `()` | `void` | Sorts with merge sort |
| `insertion_sort` | `()` | `void` | Sorts with insertion sort |
| `selection_sort` | `()` | `void` | Sorts with selection sort |
| `bubble_sort` | `()` | `void` | Sorts with bubble sort |
| `shell_sort` | `()` | `void` | Sorts with Shell sort |
| `counting_sort` | `(bool: descending = false)` | `void` | Sorts integers or characters by counting, largest first with `true` |
| `radix_sort` | `()` | `void` | Sorts integers digit by digit |
| `partial_sort` | `(unsigned long int: count)` | `void` | Puts the `count` smallest elements, in order, at the front |
| `nth_element` | `(unsigned long int: index)` | `void` | Puts the element that belongs at `index` there, smaller before and larger after |
| `is_sorted` | `()`<br>`(std::Compare<T>: comp)` | `bool` | Whether it's in order |
| `is_sorted_descending` | `()` | `bool` | Whether it's in order from largest to smallest |
| `known_sorted` | `()` | `bool` | Whether it already knows it's sorted, without looking |
| `known_sorted_descending` | `()` | `bool` | Whether it already knows it's sorted largest first |
| `forget_sorted` | `()` | `void` | Makes it forget its known order |
| `sorted` | `()`<br>`(std::Compare<T>: comp)` | `DynamicArray` | A sorted copy |
| `reversed` | `()` | `DynamicArray` | A reversed copy |
| `binary_search` | `(const T&: value)` | `bool` | Whether a sorted container has `value` |
| `lower_bound` | `(const T&: value)` | `unsigned long int` | The first index where `value` could go in a sorted container |
| `upper_bound` | `(const T&: value)` | `unsigned long int` | The last index where `value` could go |
| `binary_find` | `(const T&: value)` | `unsigned long int` | The index of `value` in a sorted container, or `std::npos` |
| `insert_sorted` | `(const T&: value)`<br>`(const T&: value, std::Compare<T>: comp)` | `unsigned long int` | Inserts into a sorted container, keeping it sorted; gives the index |
| `find_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the first element that passes `pred`, or `std::npos` |
| `find_last` | `(const T&: value)` | `unsigned long int` | The index of the last element equal to `value`, or `std::npos` |
| `find_last_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the last element that passes `pred`, or `std::npos` |
| `find_all` | `(const T&: value)` | `Vector<unsigned long int>` | Every index holding `value` |
| `count` | `(const T&: value)` | `unsigned long int` | How many elements equal `value` |
| `count_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | How many pass `pred` |
| `contains_if` | `(std::Predicate<T>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of` | `(std::Predicate<T>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of` | `(std::Predicate<T>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of` | `(std::Predicate<T>: pred)` | `bool` | Whether no element passes `pred` |
| `min_index` | `()` | `unsigned long int` | The index of the smallest element, or `std::npos` |
| `max_index` | `()` | `unsigned long int` | The index of the largest element, or `std::npos` |
| `min` | `()` | `T` | The smallest element |
| `max` | `()` | `T` | The largest element |
| `sum` | `()` | `T` | The elements added up |
| `accumulate<U>` | `(U: init, std::Combine<U, T>: op)` | `U` | `init` combined with every element by `op` |
| `for_each` | `(std::Action<T>: func)` | `void` | Calls `func` on every element, which it may change |
| `for_each_indexed` | `(function(unsigned long int, T&) -> void: func)` | `void` | Calls `func(index, element)` on every element |
| `transform` | `(std::Transform<T, T>: func)` | `void` | Replaces each element with `func(x)` |
| `map<U>` | `(std::Transform<T, U>: func)` | `Vector<U>` | A `Vector` of `func(x)` for each element |
| `filter` | `(std::Predicate<T>: pred)` | `DynamicArray` | A copy with only the elements that pass `pred` |
| `remove_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Removes the elements that pass `pred`; gives how many |
| `retain_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Keeps only the elements that pass `pred`; gives how many were removed |
| `remove_at` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove_unordered` | `(unsigned long int: index)` | `T` | Removes element `index` by moving the last element into its place, and gives it back |
| `swap_remove` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `erase_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `take_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_first_unordered` | `(const T&: value)` | `bool` | Removes the first element equal to `value` by filling from the end; gives whether there was one |
| `remove_all_unordered` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`, filling from the end; gives how many |
| `remove_if_unordered` | `(std::Predicate<T>: drop)` | `unsigned long int` | Removes the elements that pass `drop`, filling from the end; gives how many |
| `retain_if_unordered` | `(std::Predicate<T>: keep)` | `unsigned long int` | Keeps the elements that pass `keep`, filling from the end; gives how many were removed |
| `remove_range_unordered` | `(unsigned long int: start, unsigned long int: stop)` | `void` | Removes a range by filling the hole from the end |
| `take_front_unordered` | `()` | `T` | Removes the first element by moving the last into its place, and gives it back |
| `pop_front_unordered` | `()` | `T` | The same as `take_front_unordered` |
| `remove_first` | `(const T&: value)` | `bool` | Removes the first element equal to `value`; gives whether there was one |
| `unique` | `()` | `unsigned long int` | Removes repeats that are next to each other; gives how many |
| `deduplicate` | `()` | `unsigned long int` | Removes every repeat, keeping the first of each value; gives how many |
| `distinct` | `()` | `DynamicArray` | A copy with every repeat removed |
| `replace` | `(const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value`; gives how many |
| `replace_if` | `(std::Predicate<T>: pred, const T&: new_value)` | `unsigned long int` | Replaces every element that passes `pred`; gives how many |
| `rotate_left` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the front by `steps` |
| `rotate_right` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the back by `steps` |
| `shuffle` | `()` | `void` | Puts the elements in a random order |
| `swap_items` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two elements |
| `partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | Moves the elements that pass `pred` to the front; gives how many |
| `stable_partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same, keeping each group's order |
| `append` | `(const T&: value)` | `void` | Adds an element at the end |
| `prepend` | `(const T&: value)` | `void` | Adds an element at the front |
| `insert_n` | `(unsigned long int: index, unsigned long int: count, const T&: value)` | `void` | Inserts `count` copies of `value` at `index` |
| `insert_all` | `(unsigned long int: index, const DynamicArray&: items)` | `void` | Inserts every element of another container at `index` |
| `append_n` | `(unsigned long int: count, const T&: value)` | `void` | Adds `count` copies of `value` at the end |
| `insert_unordered` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` at `index` and moves the old element there to the end |
| `take` | `(unsigned long int: count)` | `DynamicArray` | A copy of the first `count` elements |
| `skip` | `(unsigned long int: count)` | `DynamicArray` | A copy without the first `count` elements |
| `slice` | `(unsigned long int: start, unsigned long int: stop)` | `DynamicArray` | A copy of the elements from `start` up to `stop` |
| `sliced` | `(long int: start, long int: stop, long int: step, bool: has_start, bool: has_stop)` | `DynamicArray` | What a `[start:stop:step]` slice calls; a `step` of 0 throws a `collection_error` |
| `starts_with` | `(const DynamicArray&: prefix)` | `bool` | Whether it begins with another container's elements |
| `ends_with` | `(const DynamicArray&: suffix)` | `bool` | Whether it ends with another container's elements |
| `where` | `(const T&: value)`<br>`(std::Predicate<T>: pred)` | `WhereQuery<DynamicArray, T>` | A `WhereQuery` over the elements equal to `value` or passing `pred` |
| `where_indices` | `(const Vector<unsigned long int>&: indices)` | `WhereQuery<DynamicArray, T>` | A `WhereQuery` over the elements at `indices` |
| `all` | `()` | `WhereQuery<DynamicArray, T>` | A `WhereQuery` over every element |
| `remaining_capacity` | `()` | `unsigned long int` | `capacity() - size()` |
| `memory_usage` | `()` | `unsigned long int` | Bytes used, capacity included |
| `max_size` | `()` | `unsigned long int` | The most elements it could ever hold |
| `needs_reallocation` | `()`<br>`(unsigned long int: count)` | `bool` | Whether adding one (or `count`) more would make it grow |
| `is_valid_index` | `(unsigned long int: index)` | `bool` | Whether `index` is in range |
| `middle_index` | `()` | `unsigned long int` | `size() / 2` |
| `try_reserve` | `(unsigned long int: wanted)` | `bool` | Reserves room, giving `false` instead of an error when memory runs out |
| `ensure_capacity` | `(unsigned long int: wanted)` | `void` | Makes sure there's room for `wanted` elements |
| `shrink` | `()` | `void` | Gives back unused capacity |
| `deallocate` | `()` | `void` | Frees the storage, leaving it empty |
| `release` | `()` | `owned[] T*` | Hands the elements over as a plain array the caller must `delete[]`, leaving it empty |
| `assign` | `(unsigned long int: count, const T&: value)` | `void` | Replaces the contents with `count` copies of `value` |
| `with_capacity` (static) | `(unsigned long int: wanted)` | `DynamicArray` | An empty array with room for `wanted` elements |
| `resize_uninit` | `(unsigned long int: count)` | `void` | Resizes without filling new elements (hardware types only) |
| `get` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `checked` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `get_or` | `(unsigned long int: index, const T&: fallback)` | `T` | Element `index`, or `fallback` when out of range |
| `middle` | `()` | `T&`<br>`const T&` | The element at `size() / 2` |
| `cbegin` | `()` | `const T*` | A read-only pointer to the first element |
| `cend` | `()` | `const T*` | A read-only pointer just past the last element |
| `crbegin` | `()` | `std::iterators::Pointer<const T, true>` | A read-only iterator at the last element, going backwards |
| `crend` | `()` | `std::iterators::Pointer<const T, true>` | A read-only iterator before the first element |
| `span` | `()`<br>`(unsigned long int: start, unsigned long int: stop)` | `Span<T>` | A `Span` over the elements, or over `start` to `stop` |
| `to_array` | `()` | `DynamicArray` | A copy |
| `copy` | `()` | `DynamicArray` | A copy |
| `copy_from` | `(const DynamicArray&: other)` | `void` | Replaces the contents with a copy of another's |
| `move_from` | `(DynamicArray&: other)` | `void` | Takes another's contents, leaving it empty |
| `emplace<Ts>` | `(unsigned long int: index, Ts&&...: args)` | `T&` | Builds an element at `index` from constructor arguments |
| `emplace_front<Ts>` | `(Ts&&...: args)` | `T&` | Builds an element at the front |
| `pop_back_count` | `(unsigned long int: count)` | `DynamicArray` | Removes the last `count` elements and gives them back |
| `pop_front_count` | `(unsigned long int: count)` | `DynamicArray` | Removes the first `count` elements and gives them back |
| `remove_back` | `()`<br>`(unsigned long int: count)` | `void` | Removes the last element, or the last `count` |
| `remove_front` | `()`<br>`(unsigned long int: count)` | `void` | Removes the first element, or the first `count` |
| `pop` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `pop_at` | `(unsigned long int: index)` | `T` | The same as `pop` |
| `pop_unordered` | `(unsigned long int: index)`<br>`(unsigned long int: start, unsigned long int: stop)` | `T`<br>`DynamicArray` | Removes element `index` (or a range) by filling from the end, and gives it back |
| `pop_at_unordered` | `(unsigned long int: index)` | `T` | The same as `pop_unordered` |
| `pop_if` | `(std::Predicate<T>: pred)` | `DynamicArray` | Removes every element that passes `pred` and gives them back, keeping order |
| `pop_if_unordered` | `(std::Predicate<T>: pred)` | `DynamicArray` | The same, filling from the end |
| `pop_by_value` | `(const T&: value)` | `DynamicArray` | Removes every element equal to `value` and gives them back |
| `pop_by_value_unordered` | `(const T&: value)` | `DynamicArray` | The same, filling from the end |
| `remove_by_value` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `remove_by_value_unordered` | `(const T&: value)` | `unsigned long int` | The same, filling from the end |
| `take_range` | `(DynamicArray&: source, unsigned long int: start, unsigned long int: stop)` | `void` | Moves elements `start` to `stop` out of `source` onto the end of this one |
| `replace_at` | `(const Vector<unsigned long int>&: indices, const T&: value)` | `void` | Sets the elements at `indices` to `value` |
| `replace_by_value` | `(const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value`; gives how many |
| `copy_within` | `(unsigned long int: source, unsigned long int: count, unsigned long int: target)` | `void` | Copies `count` elements from `source` to `target` inside the array |
| `move_within` | `(unsigned long int: source, unsigned long int: count, unsigned long int: target)` | `void` | Moves `count` elements from `source` to `target` inside the array |
| `swap_ranges` | `(unsigned long int: first, unsigned long int: second, unsigned long int: count)` | `void` | Swaps two runs of `count` elements |
| `reset` | `()` | `void` | Sets every element to `T()` |
| `deep_reset` | `()` | `void` | Sets every element to `T()` |
| `generate` | `(function() -> T: make)`<br>`(unsigned long int: start, unsigned long int: stop, function() -> T: make)` | `void` | Sets every element (or a range) to `make()` |
| `iota` | `(const T&: start, const T&: step)`<br>`(const T&: start)` | `void` | Sets the elements to `start`, `start + step`, and so on |
| `transform_in_place` | `(std::Transform<T, T>: func)`<br>`(unsigned long int: start, unsigned long int: stop, std::Transform<T, T>: func)` | `void` | Replaces each element (or a range) with `func(x)` |
| `partition_in_place` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same as `partition` |
| `stable_partition_in_place` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same as `stable_partition` |
| `unsecure_shuffle` | `()` | `void` | The same as `shuffle` |
| `count_value` | `(const T&: value)`<br>`(const T&: value, unsigned long int: start, unsigned long int: stop)` | `unsigned long int` | How many elements equal `value`, in all or a range |
| `index_of` | `(const T&: value)` | `unsigned long int` | The index of the first element equal to `value`, or `std::npos` |
| `find_indices` | `(const T&: value)` | `Vector<unsigned long int>` | Every index holding `value` |
| `find_indices_if` | `(std::Predicate<T>: pred)` | `Vector<unsigned long int>` | Every index whose element passes `pred` |
| `find_subsequence` | `(const DynamicArray&: needle)` | `unsigned long int` | Where another array first appears as a run, or `std::npos` |
| `find_last_subsequence` | `(const DynamicArray&: needle)` | `unsigned long int` | Where another array last appears as a run, or `std::npos` |
| `contains_subsequence` | `(const DynamicArray&: needle)` | `bool` | Whether another array appears as a run |
| `count_subsequence` | `(const DynamicArray&: needle)` | `unsigned long int` | How many times another array appears as a run |
| `min_max` | `()` | `Pair<T, T>` | The smallest and largest elements |
| `min_max_index` | `()` | `Pair<unsigned long int, unsigned long int>` | The indexes of the smallest and largest elements |
| `min_element_index` | `()` | `unsigned long int` | The index of the smallest element |
| `max_element_index` | `()` | `unsigned long int` | The index of the largest element |
| `equal_range` | `(const T&: value)` | `Pair<unsigned long int, unsigned long int>` | In a sorted array, the run of indexes holding `value` |
| `exponential_search` | `(const T&: value)` | `unsigned long int` | Finds `value` in a sorted array by doubling steps |
| `fibonacci_search` | `(const T&: value)` | `unsigned long int` | Finds `value` in a sorted array with Fibonacci steps |
| `mean` | `()` | `double` | The average |
| `product` | `()` | `T` | The elements multiplied |
| `frequency` | `()` | `Vector<Pair<T, unsigned long int>>` | Each distinct element with how often it appears, in order of first appearance |
| `hash` | `()` | `unsigned long int` | A hash of the elements |
| `equals` | `(const DynamicArray&: other)`<br>`(const DynamicArray&: other, std::Compare<T>: same)` | `bool` | Whether two arrays hold equal elements (by `same` if given) |
| `compare` | `(const DynamicArray&: other)` | `int` | Negative, zero or positive as this sorts before, with or after `other` |
| `accumulate_if<U>` | `(U: init, std::Predicate<T>: pred, std::Combine<U, T>: op)` | `U` | `init` combined by `op` with the elements that pass `pred` |
| `reduce` | `(std::Combine<T, T>: op)`<br>`(U: init, std::Combine<U, T>: op)` | `T`<br>`U` | The elements combined by `op`, from the left |
| `fold_right<U>` | `(U: init, function(const T&, const U&) -> U: op)`<br>`(function(const T&, const T&) -> T: op)` | `U`<br>`T` | The elements combined by `op`, from the right |
| `scan<U>` | `(U: init, std::Combine<U, T>: op)`<br>`(std::Combine<T, T>: op)` | `Vector<U>`<br>`DynamicArray` | Every running result of combining the elements by `op` |
| `prefix_sum` | `()` | `DynamicArray` | The running totals |
| `map_indexed<U>` | `(function(unsigned long int, const T&) -> U: func)` | `Vector<U>` | A `Vector` of `func(index, x)` |
| `filter_indexed` | `(function(unsigned long int, const T&) -> bool: pred)` | `DynamicArray` | A copy with only the elements where `pred(index, x)` is true |
| `flat_map<U>` | `(function(const T&) -> Vector<U>: func)` | `Vector<U>` | Every `func(x)` joined into one `Vector` |
| `zip_with<U>` | `(const DynamicArray&: other, function(const T&, const T&) -> U: func)` | `Vector<U>` | A `Vector` of `func(a, b)` for pairs from both arrays |
| `take_while` | `(std::Predicate<T>: pred)` | `DynamicArray` | A copy of the elements before the first one that fails `pred` |
| `drop_while` | `(std::Predicate<T>: pred)` | `DynamicArray` | A copy from the first element that fails `pred` on |
| `group_by<K>` | `(std::Transform<T, K>: key)` | `Vector<DynamicArray>` | The elements grouped by `key(x)` |
| `chunks` | `(unsigned long int: chunk_size)` | `Vector<Span<T>>` | Spans of `chunk_size` elements (the last may be shorter) |
| `windows` | `(unsigned long int: window_size)` | `Vector<Span<T>>` | Every run of `window_size` elements, as spans |
| `split` | `(const T&: delimiter, bool: keep_empty = true)` | `Vector<DynamicArray>` | The pieces between each `delimiter` |
| `split_if` | `(std::Predicate<T>: is_delimiter, bool: keep_empty = true)` | `Vector<DynamicArray>` | The pieces between the elements that pass `is_delimiter` |
| `concat` | `(const DynamicArray&: other)` | `DynamicArray` | A copy with another array's elements added |
| `union_with` | `(const DynamicArray&: other)` | `DynamicArray` | The elements in either array, without repeats |
| `intersect` | `(const DynamicArray&: other)` | `DynamicArray` | The elements in both arrays |
| `difference` | `(const DynamicArray&: other)` | `DynamicArray` | The elements not in `other` |
| `stable_sorted` | `()`<br>`(std::Compare<T>: comp)` | `DynamicArray` | A sorted copy, keeping equal elements in order |
| `counting_sort_desc` | `()` | `void` | Counting sort, largest first |
| `radix_sort_lsd` | `()` | `void` | Radix sort from the least significant digit |
| `radix_sort_msd` | `()` | `void` | Radix sort from the most significant digit |
| `radix_sort_lsd_desc` | `()` | `void` | LSD radix sort, largest first |
| `radix_sort_msd_desc` | `()` | `void` | MSD radix sort, largest first |
| `parallel_for_each` | `(std::Action<T>: func, unsigned int: threads = 0u)` | `void` | `for_each` split over `threads` threads (0 means one per core) |
| `parallel_for_each_indexed` | `(function(unsigned long int, T&) -> void: func, unsigned int: threads = 0u)` | `void` | `for_each_indexed` split over threads |
| `parallel_transform` | `(std::Transform<T, T>: func, unsigned int: threads = 0u)` | `void` | `transform` split over threads |
| `parallel_count_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `count_if` split over threads |
| `parallel_find_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `find_if` split over threads |
| `parallel_any_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `any_of` split over threads |
| `parallel_all_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `all_of` split over threads |
| `parallel_none_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `none_of` split over threads |
| `parallel_reduce` | `(const T&: init, std::Combine<T, T>: combine, unsigned int: threads = 0u)` | `T` | The elements combined by `combine` from `init`, split over threads; `combine` must not care about order |
| `parallel_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `sort_unstable` split over threads |
| `parallel_stable_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `stable_sort` split over threads |
| `parallel_count` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `count` split over threads |
| `parallel_find` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `find` split over threads |
| `parallel_contains` | `(const T&: value, unsigned int: threads = 0u)` | `bool` | `contains` split over threads |
| `parallel_min_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `min_index` split over threads |
| `parallel_max_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `max_index` split over threads |
| `parallel_sum` | `(unsigned int: threads = 0u)` | `T` | `sum` split over threads |
| `parallel_min` | `(unsigned int: threads = 0u)` | `T` | `min` split over threads |
| `parallel_max` | `(unsigned int: threads = 0u)` | `T` | `max` split over threads |
| `swap` | `(DynamicArray&: other)` | `void` | Exchanges contents with another |
| `operator==` | `(const DynamicArray&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const DynamicArray&: other)` | `bool` | True when the two differ |

### `std::collections::SmallVector<T, N>` (class)

A growable array that keeps its first few elements inside the object.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `SmallVector(...)` | `()`<br>`(T...: items)` | — | Empty, `count` default elements, or `count` copies of `value` |
| `size` | `()` | `unsigned long int` | How many elements |
| `capacity` | `()` | `unsigned long int` | How many elements fit before it has to grow |
| `empty` | `()` | `bool` | Whether it has no elements |
| `is_inline` | `()` | `bool` | Whether the elements still fit inside the object |
| `data` | `()` | `T*`<br>`const T*` | A pointer to the first element |
| `begin` | `()` | `T*`<br>`const T*` | The first element, for `for` loops |
| `end` | `()` | `T*`<br>`const T*` | Just past the last element |
| `rbegin` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator at the last element, going backwards |
| `rend` | `()` | `std::iterators::Pointer<T, true>`<br>`std::iterators::Pointer<const T, true>` | An iterator just before the first element |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<T, true>>`<br>`std::iterators::Range<std::iterators::Pointer<const T, true>>` | A range that walks from the back |
| `check_bounds` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `void` | Stops the program with an error if `index` is out of range |
| `operator[]` | `(unsigned long int: index)`<br>`(std::hardware_int64: index)` | `T&`<br>`const T&` | Element `index`, unchecked and fast. Use `at` for a checked read |
| `hardware_size` | `()` | `std::hardware_int64` | The size as a hardware integer |
| `at` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `reserve` | `(unsigned long int: wanted)` | `void` | Makes room for `wanted` elements |
| `push_back` | `(const T&: value)`<br>`(T&&: value)` | `void` | Adds an element at the end |
| `emplace_back<Ts>` | `(Ts&&...: args)` | `T&` | Builds an element at the end from constructor arguments |
| `push_front` | `(const T&: value)` | `void` | Adds an element at the front |
| `pop_front` | `()` | `T` | Removes and gives back the first element |
| `fill` | `(const T&: value)` | `void` | Sets every element to `value` |
| `pop_back` | `()` | `T` | Removes and gives back the last element |
| `insert` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` in at `index` |
| `erase` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `resize` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: value)` | `void` | Changes the size, filling new elements with `T()` or `value` |
| `clear` | `()` | `void` | Removes every element |
| `shrink_to_fit` | `()` | `void` | Gives back unused capacity |
| `reverse` | `()` | `void` | Reverses the order in place |
| `find` | `(const T&: value)` | `unsigned long int` | The index of the first element equal to `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts smallest first (or by `comp`), keeping equal elements in order, picking the fastest method for the type |
| `sort_descending` | `()` | `void` | Sorts largest first |
| `sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, keeping equal keys in order |
| `sort_by_descending<K>` | `(std::Transform<T, K>: key)` | `void` | Sorts by `key(x)`, largest first |
| `stable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts, keeping equal elements in order |
| `sort_unstable` | `()`<br>`(std::Compare<T>: comp)` | `void` | Sorts without keeping equal elements in order, at the same speed on every input |
| `sort_unstable_descending` | `()` | `void` | Sorts largest first without keeping equal elements in order |
| `unstable_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The same as `sort_unstable` |
| `auto_sort` | `()`<br>`(std::Compare<T>: comp)` | `void` | The fastest sort: returns at once when known sorted, and uses any order already there |
| `auto_sort_descending` | `()` | `void` | The fastest sort, largest first |
| `stable_sort_by<K>` | `(std::Transform<T, K>: key)` | `void` | The same as `sort_by` |
| `heap_sort` | `()` | `void` | Sorts with heapsort |
| `quick_sort` | `()` | `void` | Sorts with quicksort |
| `merge_sort` | `()` | `void` | Sorts with merge sort |
| `insertion_sort` | `()` | `void` | Sorts with insertion sort |
| `selection_sort` | `()` | `void` | Sorts with selection sort |
| `bubble_sort` | `()` | `void` | Sorts with bubble sort |
| `shell_sort` | `()` | `void` | Sorts with Shell sort |
| `counting_sort` | `(bool: descending = false)` | `void` | Sorts integers or characters by counting, largest first with `true` |
| `radix_sort` | `()` | `void` | Sorts integers digit by digit |
| `partial_sort` | `(unsigned long int: count)` | `void` | Puts the `count` smallest elements, in order, at the front |
| `nth_element` | `(unsigned long int: index)` | `void` | Puts the element that belongs at `index` there, smaller before and larger after |
| `is_sorted` | `()`<br>`(std::Compare<T>: comp)` | `bool` | Whether it's in order |
| `is_sorted_descending` | `()` | `bool` | Whether it's in order from largest to smallest |
| `known_sorted` | `()` | `bool` | Whether it already knows it's sorted, without looking |
| `known_sorted_descending` | `()` | `bool` | Whether it already knows it's sorted largest first |
| `forget_sorted` | `()` | `void` | Makes it forget its known order |
| `sorted` | `()`<br>`(std::Compare<T>: comp)` | `SmallVector` | A sorted copy |
| `reversed` | `()` | `SmallVector` | A reversed copy |
| `binary_search` | `(const T&: value)` | `bool` | Whether a sorted container has `value` |
| `lower_bound` | `(const T&: value)` | `unsigned long int` | The first index where `value` could go in a sorted container |
| `upper_bound` | `(const T&: value)` | `unsigned long int` | The last index where `value` could go |
| `binary_find` | `(const T&: value)` | `unsigned long int` | The index of `value` in a sorted container, or `std::npos` |
| `insert_sorted` | `(const T&: value)`<br>`(const T&: value, std::Compare<T>: comp)` | `unsigned long int` | Inserts into a sorted container, keeping it sorted; gives the index |
| `find_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the first element that passes `pred`, or `std::npos` |
| `find_last` | `(const T&: value)` | `unsigned long int` | The index of the last element equal to `value`, or `std::npos` |
| `find_last_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the last element that passes `pred`, or `std::npos` |
| `find_all` | `(const T&: value)` | `Vector<unsigned long int>` | Every index holding `value` |
| `count` | `(const T&: value)` | `unsigned long int` | How many elements equal `value` |
| `count_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | How many pass `pred` |
| `contains_if` | `(std::Predicate<T>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of` | `(std::Predicate<T>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of` | `(std::Predicate<T>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of` | `(std::Predicate<T>: pred)` | `bool` | Whether no element passes `pred` |
| `min_index` | `()` | `unsigned long int` | The index of the smallest element, or `std::npos` |
| `max_index` | `()` | `unsigned long int` | The index of the largest element, or `std::npos` |
| `min` | `()` | `T` | The smallest element |
| `max` | `()` | `T` | The largest element |
| `sum` | `()` | `T` | The elements added up |
| `accumulate<U>` | `(U: init, std::Combine<U, T>: op)` | `U` | `init` combined with every element by `op` |
| `for_each` | `(std::Action<T>: func)` | `void` | Calls `func` on every element, which it may change |
| `for_each_indexed` | `(function(unsigned long int, T&) -> void: func)` | `void` | Calls `func(index, element)` on every element |
| `transform` | `(std::Transform<T, T>: func)` | `void` | Replaces each element with `func(x)` |
| `map<U>` | `(std::Transform<T, U>: func)` | `Vector<U>` | A `Vector` of `func(x)` for each element |
| `filter` | `(std::Predicate<T>: pred)` | `SmallVector` | A copy with only the elements that pass `pred` |
| `remove_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Removes the elements that pass `pred`; gives how many |
| `retain_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | Keeps only the elements that pass `pred`; gives how many were removed |
| `remove_at` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `remove_unordered` | `(unsigned long int: index)` | `T` | Removes element `index` by moving the last element into its place, and gives it back |
| `swap_remove` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `erase_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `take_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_at_unordered` | `(unsigned long int: index)` | `T` | The same as `remove_unordered` |
| `remove_first_unordered` | `(const T&: value)` | `bool` | Removes the first element equal to `value` by filling from the end; gives whether there was one |
| `remove_all_unordered` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`, filling from the end; gives how many |
| `remove_if_unordered` | `(std::Predicate<T>: drop)` | `unsigned long int` | Removes the elements that pass `drop`, filling from the end; gives how many |
| `retain_if_unordered` | `(std::Predicate<T>: keep)` | `unsigned long int` | Keeps the elements that pass `keep`, filling from the end; gives how many were removed |
| `remove_range_unordered` | `(unsigned long int: start, unsigned long int: stop)` | `void` | Removes a range by filling the hole from the end |
| `remove_first` | `(const T&: value)` | `bool` | Removes the first element equal to `value`; gives whether there was one |
| `unique` | `()` | `unsigned long int` | Removes repeats that are next to each other; gives how many |
| `deduplicate` | `()` | `unsigned long int` | Removes every repeat, keeping the first of each value; gives how many |
| `distinct` | `()` | `SmallVector` | A copy with every repeat removed |
| `replace` | `(const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value`; gives how many |
| `replace_if` | `(std::Predicate<T>: pred, const T&: new_value)` | `unsigned long int` | Replaces every element that passes `pred`; gives how many |
| `rotate_left` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the front by `steps` |
| `rotate_right` | `(unsigned long int: steps = 1)` | `void` | Rotates towards the back by `steps` |
| `shuffle` | `()` | `void` | Puts the elements in a random order |
| `swap_items` | `(unsigned long int: a, unsigned long int: b)` | `void` | Swaps two elements |
| `partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | Moves the elements that pass `pred` to the front; gives how many |
| `stable_partition` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same, keeping each group's order |
| `append` | `(const T&: value)` | `void` | Adds an element at the end |
| `prepend` | `(const T&: value)` | `void` | Adds an element at the front |
| `insert_n` | `(unsigned long int: index, unsigned long int: count, const T&: value)` | `void` | Inserts `count` copies of `value` at `index` |
| `insert_all` | `(unsigned long int: index, const SmallVector&: items)` | `void` | Inserts every element of another container at `index` |
| `append_n` | `(unsigned long int: count, const T&: value)` | `void` | Adds `count` copies of `value` at the end |
| `insert_unordered` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` at `index` and moves the old element there to the end |
| `take` | `(unsigned long int: count)` | `SmallVector` | A copy of the first `count` elements |
| `skip` | `(unsigned long int: count)` | `SmallVector` | A copy without the first `count` elements |
| `slice` | `(unsigned long int: start, unsigned long int: stop)` | `SmallVector` | A copy of the elements from `start` up to `stop` |
| `sliced` | `(long int: start, long int: stop, long int: step, bool: has_start, bool: has_stop)` | `SmallVector` | What a `[start:stop:step]` slice calls; a `step` of 0 throws a `collection_error` |
| `starts_with` | `(const SmallVector&: prefix)` | `bool` | Whether it begins with another container's elements |
| `ends_with` | `(const SmallVector&: suffix)` | `bool` | Whether it ends with another container's elements |
| `where` | `(const T&: value)`<br>`(std::Predicate<T>: pred)` | `WhereQuery<SmallVector, T>` | A `WhereQuery` over the elements equal to `value` or passing `pred` |
| `where_indices` | `(const Vector<unsigned long int>&: indices)` | `WhereQuery<SmallVector, T>` | A `WhereQuery` over the elements at `indices` |
| `all` | `()` | `WhereQuery<SmallVector, T>` | A `WhereQuery` over every element |
| `remaining_capacity` | `()` | `unsigned long int` | `capacity() - size()` |
| `memory_usage` | `()` | `unsigned long int` | Bytes used, capacity included |
| `max_size` | `()` | `unsigned long int` | The most elements it could ever hold |
| `needs_reallocation` | `()`<br>`(unsigned long int: count)` | `bool` | Whether adding one (or `count`) more would make it grow |
| `is_valid_index` | `(unsigned long int: index)` | `bool` | Whether `index` is in range |
| `middle_index` | `()` | `unsigned long int` | `size() / 2` |
| `try_reserve` | `(unsigned long int: wanted)` | `bool` | Reserves room, giving `false` instead of an error when memory runs out |
| `ensure_capacity` | `(unsigned long int: wanted)` | `void` | Makes sure there's room for `wanted` elements |
| `shrink` | `()` | `void` | Gives back unused capacity |
| `deallocate` | `()` | `void` | Frees the storage, leaving it empty |
| `release` | `()` | `owned[] T*` | Hands the elements over as a plain array the caller must `delete[]`, leaving it empty |
| `assign` | `(unsigned long int: count, const T&: value)` | `void` | Replaces the contents with `count` copies of `value` |
| `with_capacity` (static) | `(unsigned long int: wanted)` | `SmallVector` | An empty array with room for `wanted` elements |
| `resize_uninit` | `(unsigned long int: count)` | `void` | Resizes without filling new elements (hardware types only) |
| `get` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `checked` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index`, checked |
| `get_or` | `(unsigned long int: index, const T&: fallback)` | `T` | Element `index`, or `fallback` when out of range |
| `middle` | `()` | `T&`<br>`const T&` | The element at `size() / 2` |
| `cbegin` | `()` | `const T*` | A read-only pointer to the first element |
| `cend` | `()` | `const T*` | A read-only pointer just past the last element |
| `crbegin` | `()` | `std::iterators::Pointer<const T, true>` | A read-only iterator at the last element, going backwards |
| `crend` | `()` | `std::iterators::Pointer<const T, true>` | A read-only iterator before the first element |
| `span` | `()`<br>`(unsigned long int: start, unsigned long int: stop)` | `Span<T>` | A `Span` over the elements, or over `start` to `stop` |
| `to_array` | `()` | `SmallVector` | A copy |
| `copy` | `()` | `SmallVector` | A copy |
| `copy_from` | `(const SmallVector&: other)` | `void` | Replaces the contents with a copy of another's |
| `move_from` | `(SmallVector&: other)` | `void` | Takes another's contents, leaving it empty |
| `emplace<Ts>` | `(unsigned long int: index, Ts&&...: args)` | `T&` | Builds an element at `index` from constructor arguments |
| `emplace_front<Ts>` | `(Ts&&...: args)` | `T&` | Builds an element at the front |
| `pop_back_count` | `(unsigned long int: count)` | `SmallVector` | Removes the last `count` elements and gives them back |
| `pop_front_count` | `(unsigned long int: count)` | `SmallVector` | Removes the first `count` elements and gives them back |
| `remove_back` | `()`<br>`(unsigned long int: count)` | `void` | Removes the last element, or the last `count` |
| `remove_front` | `()`<br>`(unsigned long int: count)` | `void` | Removes the first element, or the first `count` |
| `pop` | `(unsigned long int: index)` | `T` | Removes and gives back element `index` |
| `pop_at` | `(unsigned long int: index)` | `T` | The same as `pop` |
| `pop_unordered` | `(unsigned long int: index)`<br>`(unsigned long int: start, unsigned long int: stop)` | `T`<br>`SmallVector` | Removes element `index` (or a range) by filling from the end, and gives it back |
| `pop_at_unordered` | `(unsigned long int: index)` | `T` | The same as `pop_unordered` |
| `pop_if` | `(std::Predicate<T>: pred)` | `SmallVector` | Removes every element that passes `pred` and gives them back, keeping order |
| `pop_if_unordered` | `(std::Predicate<T>: pred)` | `SmallVector` | The same, filling from the end |
| `pop_by_value` | `(const T&: value)` | `SmallVector` | Removes every element equal to `value` and gives them back |
| `pop_by_value_unordered` | `(const T&: value)` | `SmallVector` | The same, filling from the end |
| `remove_by_value` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `remove_by_value_unordered` | `(const T&: value)` | `unsigned long int` | The same, filling from the end |
| `take_range` | `(SmallVector&: source, unsigned long int: start, unsigned long int: stop)` | `void` | Moves elements `start` to `stop` out of `source` onto the end of this one |
| `replace_at` | `(const Vector<unsigned long int>&: indices, const T&: value)` | `void` | Sets the elements at `indices` to `value` |
| `replace_by_value` | `(const T&: old_value, const T&: new_value)` | `unsigned long int` | Replaces every `old_value` with `new_value`; gives how many |
| `copy_within` | `(unsigned long int: source, unsigned long int: count, unsigned long int: target)` | `void` | Copies `count` elements from `source` to `target` inside the array |
| `move_within` | `(unsigned long int: source, unsigned long int: count, unsigned long int: target)` | `void` | Moves `count` elements from `source` to `target` inside the array |
| `swap_ranges` | `(unsigned long int: first, unsigned long int: second, unsigned long int: count)` | `void` | Swaps two runs of `count` elements |
| `reset` | `()` | `void` | Sets every element to `T()` |
| `deep_reset` | `()` | `void` | Sets every element to `T()` |
| `generate` | `(function() -> T: make)`<br>`(unsigned long int: start, unsigned long int: stop, function() -> T: make)` | `void` | Sets every element (or a range) to `make()` |
| `iota` | `(const T&: start, const T&: step)`<br>`(const T&: start)` | `void` | Sets the elements to `start`, `start + step`, and so on |
| `transform_in_place` | `(std::Transform<T, T>: func)`<br>`(unsigned long int: start, unsigned long int: stop, std::Transform<T, T>: func)` | `void` | Replaces each element (or a range) with `func(x)` |
| `partition_in_place` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same as `partition` |
| `stable_partition_in_place` | `(std::Predicate<T>: pred)` | `unsigned long int` | The same as `stable_partition` |
| `unsecure_shuffle` | `()` | `void` | The same as `shuffle` |
| `count_value` | `(const T&: value)`<br>`(const T&: value, unsigned long int: start, unsigned long int: stop)` | `unsigned long int` | How many elements equal `value`, in all or a range |
| `index_of` | `(const T&: value)` | `unsigned long int` | The index of the first element equal to `value`, or `std::npos` |
| `find_indices` | `(const T&: value)` | `Vector<unsigned long int>` | Every index holding `value` |
| `find_indices_if` | `(std::Predicate<T>: pred)` | `Vector<unsigned long int>` | Every index whose element passes `pred` |
| `find_subsequence` | `(const SmallVector&: needle)` | `unsigned long int` | Where another array first appears as a run, or `std::npos` |
| `find_last_subsequence` | `(const SmallVector&: needle)` | `unsigned long int` | Where another array last appears as a run, or `std::npos` |
| `contains_subsequence` | `(const SmallVector&: needle)` | `bool` | Whether another array appears as a run |
| `count_subsequence` | `(const SmallVector&: needle)` | `unsigned long int` | How many times another array appears as a run |
| `min_max` | `()` | `Pair<T, T>` | The smallest and largest elements |
| `min_max_index` | `()` | `Pair<unsigned long int, unsigned long int>` | The indexes of the smallest and largest elements |
| `min_element_index` | `()` | `unsigned long int` | The index of the smallest element |
| `max_element_index` | `()` | `unsigned long int` | The index of the largest element |
| `equal_range` | `(const T&: value)` | `Pair<unsigned long int, unsigned long int>` | In a sorted array, the run of indexes holding `value` |
| `exponential_search` | `(const T&: value)` | `unsigned long int` | Finds `value` in a sorted array by doubling steps |
| `fibonacci_search` | `(const T&: value)` | `unsigned long int` | Finds `value` in a sorted array with Fibonacci steps |
| `mean` | `()` | `double` | The average |
| `product` | `()` | `T` | The elements multiplied |
| `frequency` | `()` | `Vector<Pair<T, unsigned long int>>` | Each distinct element with how often it appears, in order of first appearance |
| `hash` | `()` | `unsigned long int` | A hash of the elements |
| `equals` | `(const SmallVector&: other)`<br>`(const SmallVector&: other, std::Compare<T>: same)` | `bool` | Whether two arrays hold equal elements (by `same` if given) |
| `compare` | `(const SmallVector&: other)` | `int` | Negative, zero or positive as this sorts before, with or after `other` |
| `accumulate_if<U>` | `(U: init, std::Predicate<T>: pred, std::Combine<U, T>: op)` | `U` | `init` combined by `op` with the elements that pass `pred` |
| `reduce` | `(std::Combine<T, T>: op)`<br>`(U: init, std::Combine<U, T>: op)` | `T`<br>`U` | The elements combined by `op`, from the left |
| `fold_right<U>` | `(U: init, function(const T&, const U&) -> U: op)`<br>`(function(const T&, const T&) -> T: op)` | `U`<br>`T` | The elements combined by `op`, from the right |
| `scan<U>` | `(U: init, std::Combine<U, T>: op)`<br>`(std::Combine<T, T>: op)` | `Vector<U>`<br>`SmallVector` | Every running result of combining the elements by `op` |
| `prefix_sum` | `()` | `SmallVector` | The running totals |
| `map_indexed<U>` | `(function(unsigned long int, const T&) -> U: func)` | `Vector<U>` | A `Vector` of `func(index, x)` |
| `filter_indexed` | `(function(unsigned long int, const T&) -> bool: pred)` | `SmallVector` | A copy with only the elements where `pred(index, x)` is true |
| `flat_map<U>` | `(function(const T&) -> Vector<U>: func)` | `Vector<U>` | Every `func(x)` joined into one `Vector` |
| `zip_with<U>` | `(const SmallVector&: other, function(const T&, const T&) -> U: func)` | `Vector<U>` | A `Vector` of `func(a, b)` for pairs from both arrays |
| `take_while` | `(std::Predicate<T>: pred)` | `SmallVector` | A copy of the elements before the first one that fails `pred` |
| `drop_while` | `(std::Predicate<T>: pred)` | `SmallVector` | A copy from the first element that fails `pred` on |
| `group_by<K>` | `(std::Transform<T, K>: key)` | `Vector<SmallVector>` | The elements grouped by `key(x)` |
| `chunks` | `(unsigned long int: chunk_size)` | `Vector<Span<T>>` | Spans of `chunk_size` elements (the last may be shorter) |
| `windows` | `(unsigned long int: window_size)` | `Vector<Span<T>>` | Every run of `window_size` elements, as spans |
| `split` | `(const T&: delimiter, bool: keep_empty = true)` | `Vector<SmallVector>` | The pieces between each `delimiter` |
| `split_if` | `(std::Predicate<T>: is_delimiter, bool: keep_empty = true)` | `Vector<SmallVector>` | The pieces between the elements that pass `is_delimiter` |
| `concat` | `(const SmallVector&: other)` | `SmallVector` | A copy with another array's elements added |
| `union_with` | `(const SmallVector&: other)` | `SmallVector` | The elements in either array, without repeats |
| `intersect` | `(const SmallVector&: other)` | `SmallVector` | The elements in both arrays |
| `difference` | `(const SmallVector&: other)` | `SmallVector` | The elements not in `other` |
| `stable_sorted` | `()`<br>`(std::Compare<T>: comp)` | `SmallVector` | A sorted copy, keeping equal elements in order |
| `counting_sort_desc` | `()` | `void` | Counting sort, largest first |
| `radix_sort_lsd` | `()` | `void` | Radix sort from the least significant digit |
| `radix_sort_msd` | `()` | `void` | Radix sort from the most significant digit |
| `radix_sort_lsd_desc` | `()` | `void` | LSD radix sort, largest first |
| `radix_sort_msd_desc` | `()` | `void` | MSD radix sort, largest first |
| `parallel_for_each` | `(std::Action<T>: func, unsigned int: threads = 0u)` | `void` | `for_each` split over `threads` threads (0 means one per core) |
| `parallel_for_each_indexed` | `(function(unsigned long int, T&) -> void: func, unsigned int: threads = 0u)` | `void` | `for_each_indexed` split over threads |
| `parallel_transform` | `(std::Transform<T, T>: func, unsigned int: threads = 0u)` | `void` | `transform` split over threads |
| `parallel_count_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `count_if` split over threads |
| `parallel_find_if` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `unsigned long int` | `find_if` split over threads |
| `parallel_any_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `any_of` split over threads |
| `parallel_all_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `all_of` split over threads |
| `parallel_none_of` | `(std::Predicate<T>: pred, unsigned int: threads = 0u)` | `bool` | `none_of` split over threads |
| `parallel_reduce` | `(const T&: init, std::Combine<T, T>: combine, unsigned int: threads = 0u)` | `T` | The elements combined by `combine` from `init`, split over threads; `combine` must not care about order |
| `parallel_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `sort_unstable` split over threads |
| `parallel_stable_sort` | `(std::Compare<T>: comp, unsigned int: threads = 0u)`<br>`(unsigned int: threads = 0u)` | `void` | `stable_sort` split over threads |
| `parallel_count` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `count` split over threads |
| `parallel_find` | `(const T&: value, unsigned int: threads = 0u)` | `unsigned long int` | `find` split over threads |
| `parallel_contains` | `(const T&: value, unsigned int: threads = 0u)` | `bool` | `contains` split over threads |
| `parallel_min_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `min_index` split over threads |
| `parallel_max_index` | `(unsigned int: threads = 0u)` | `unsigned long int` | `max_index` split over threads |
| `parallel_sum` | `(unsigned int: threads = 0u)` | `T` | `sum` split over threads |
| `parallel_min` | `(unsigned int: threads = 0u)` | `T` | `min` split over threads |
| `parallel_max` | `(unsigned int: threads = 0u)` | `T` | `max` split over threads |
| `swap` | `(SmallVector&: other)` | `void` | Exchanges contents with another |
| `operator==` | `(const SmallVector&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const SmallVector&: other)` | `bool` | True when the two differ |

### `std::collections::LinkedList<T>` (class)

A doubly linked list.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `std::iterators::Linked<Node, T>` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Linked<Node, T, true>` | Its reverse iterator type |
| `LinkedList(...)` | `()`<br>`(T...: items)`<br>`(const LinkedList&: other)`<br>`(LinkedList&&: other)` | — | Empty, or from the given elements |
| `operator=` | `(const LinkedList&: other)`<br>`(LinkedList&&: other)` | `LinkedList&` | Replaces the contents with a copy of another's |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it has none |
| `begin` | `()` | `Iterator` | The first element, for `for` loops |
| `end` | `()` | `Iterator` | Just past the last |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last element, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `push_back` | `(const T&: value)` | `void` | Adds at the end |
| `push_front` | `(const T&: value)` | `void` | Adds at the front |
| `pop_back` | `()` | `T` | Removes and gives back the last element |
| `pop_front` | `()` | `T` | Removes and gives back the first element |
| `operator[]` | `(unsigned long int: index)` | `T&` | Element `index` |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `insert` | `(unsigned long int: index, const T&: value)` | `void` | Puts `value` in at `index` |
| `erase` | `(unsigned long int: index)` | `T` | Removes element `index` |
| `remove` | `(const T&: value)` | `unsigned long int` | Removes every element equal to `value`; gives how many |
| `clear` | `()` | `void` | Removes every element |
| `find` | `(const T&: value)` | `unsigned long int` | The index of `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `reverse` | `()` | `void` | Reverses the order |
| `to_vector` | `()` | `Vector<T>` | A copy as a `Vector` |
| `count` | `(const T&: value)` | `unsigned long int` | How many equal `value` |
| `count_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | How many pass `pred` |
| `find_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the first element that passes `pred`, or `std::npos` |
| `contains_if` | `(std::Predicate<T>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of` | `(std::Predicate<T>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of` | `(std::Predicate<T>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of` | `(std::Predicate<T>: pred)` | `bool` | Whether no element passes `pred` |
| `for_each` | `(std::Action<T>: func)` | `void` | Calls `func` on every element |
| `transform` | `(std::Transform<T, T>: func)` | `void` | Replaces each element with `func(x)` |
| `sort` | `(std::Compare<T>: comp)`<br>`()` | `void` | Sorts in place |
| `stable_sort` | `(std::Compare<T>: comp)`<br>`()` | `void` | Sorts, keeping equal elements in order |
| `is_sorted` | `()` | `bool` | Whether it's in order |
| `min` | `()` | `T` | The smallest element |
| `max` | `()` | `T` | The largest element |
| `where` | `(const T&: value)`<br>`(std::Predicate<T>: pred)` | `WhereQuery<LinkedList, T>` | A `WhereQuery` over the matching elements |

### `std::collections::Deque<T>` (class)

A double-ended queue: fast at both ends.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `std::iterators::Indexed<Deque, T>` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Indexed<Deque, T, true>` | Its reverse iterator type |
| `Deque(...)` | `()`<br>`(T...: items)`<br>`(const Deque&: other)`<br>`(Deque&&: other)` | — | Empty, or from the given elements |
| `operator=` | `(const Deque&: other)`<br>`(Deque&&: other)` | `Deque&` | Replaces the contents with a copy of another's |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it has none |
| `begin` | `()` | `Iterator` | The first element, for `for` loops |
| `end` | `()` | `Iterator` | Just past the last |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last element, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `operator[]` | `(unsigned long int: index)` | `T&`<br>`const T&` | Element `index` |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `push_back` | `(const T&: value)` | `void` | Adds at the end |
| `push_front` | `(const T&: value)` | `void` | Adds at the front |
| `pop_back` | `()` | `T` | Removes and gives back the last element |
| `pop_front` | `()` | `T` | Removes and gives back the first element |
| `clear` | `()` | `void` | Removes every element |
| `find` | `(const T&: value)` | `unsigned long int` | The index of `value`, or `std::npos` |
| `contains` | `(const T&: value)` | `bool` | Whether an element equals `value` |
| `to_vector` | `()` | `Vector<T>` | A copy as a `Vector` |
| `count` | `(const T&: value)` | `unsigned long int` | How many equal `value` |
| `count_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | How many pass `pred` |
| `find_if` | `(std::Predicate<T>: pred)` | `unsigned long int` | The index of the first element that passes `pred`, or `std::npos` |
| `contains_if` | `(std::Predicate<T>: pred)` | `bool` | Whether an element passes `pred` |
| `all_of` | `(std::Predicate<T>: pred)` | `bool` | Whether every element passes `pred` |
| `any_of` | `(std::Predicate<T>: pred)` | `bool` | Whether some element passes `pred` |
| `none_of` | `(std::Predicate<T>: pred)` | `bool` | Whether no element passes `pred` |
| `for_each` | `(std::Action<T>: func)` | `void` | Calls `func` on every element |
| `transform` | `(std::Transform<T, T>: func)` | `void` | Replaces each element with `func(x)` |
| `sort` | `(std::Compare<T>: comp)`<br>`()` | `void` | Sorts in place |
| `stable_sort` | `(std::Compare<T>: comp)`<br>`()` | `void` | Sorts, keeping equal elements in order |
| `is_sorted` | `()` | `bool` | Whether it's in order |
| `min` | `()` | `T` | The smallest element |
| `max` | `()` | `T` | The largest element |
| `where` | `(const T&: value)`<br>`(std::Predicate<T>: pred)` | `WhereQuery<Deque, T>` | A `WhereQuery` over the matching elements |

### `std::collections::Stack<T>` (class)

Last in, first out.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Stack(...)` | `()` | — | An empty stack |
| `push` | `(const T&: value)` | `void` | Adds on top |
| `pop` | `()` | `T` | Removes and gives back the top |
| `top` | `()` | `T&` | The top element |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it's empty |
| `clear` | `()` | `void` | Removes every element |

### `std::collections::Queue<T>` (class)

First in, first out.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Queue(...)` | `()` | — | An empty queue |
| `push` | `(const T&: value)` | `void` | Adds at the back |
| `pop` | `()` | `T` | Removes and gives back the front |
| `front` | `()` | `T&` | The front element |
| `back` | `()` | `T&` | The back element |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it's empty |
| `clear` | `()` | `void` | Removes every element |

### `std::collections::PriorityQueue<T, Largest>` (class)

Always gives the largest element first, or the smallest with `Largest = false`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `PriorityQueue(...)` | `()`<br>`(T...: items)` | — | An empty queue, ordered by `<` or by `comp` |
| `push` | `(const T&: value)` | `void` | Adds an element |
| `top` | `()` | `const T&` | The element that comes out next |
| `pop` | `()` | `T` | Removes and gives back the element that comes out next |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | Whether it's empty |
| `clear` | `()` | `void` | Removes every element |

### `std::collections::UnorderedMap<K, V>` (class)

Keys to values, found by hash.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `std::iterators::Sparse<Pair<K, V>>` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Sparse<Pair<K, V>, true>` | Its reverse iterator type |
| `UnorderedMap(...)` | `()`<br>`(const UnorderedMap&: other)`<br>`(UnorderedMap&&: other)` | — | An empty map |
| `operator=` | `(const UnorderedMap&: other)`<br>`(UnorderedMap&&: other)` | `UnorderedMap&` | Replaces the contents with a copy of another's |
| `size` | `()` | `unsigned long int` | How many entries |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Iterator` | The first entry, for `for` loops |
| `end` | `()` | `Iterator` | Past the last entry |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last entry, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `insert` | `(const K&: key, const V&: value)` | `bool` | Adds a key and value if the key is missing; gives whether it did |
| `set` | `(const K&: key, const V&: value)` | `void` | Sets a key's value, adding it if needed |
| `operator[]` | `(const K&: key)` | `V&` | The value for `key`, adding a default one if it's missing |
| `at` | `(const K&: key)` | `V&` | The value for `key`; throws a `collection_error` when missing |
| `find` | `(const K&: key)` | `V*` | A pointer to the value, or `nullptr` |
| `get` | `(const K&: key, const V&: fallback)` | `V` | The value for `key`, or `fallback` |
| `contains` | `(const K&: key)` | `bool` | Whether `key` is there |
| `remove` | `(const K&: key)` | `bool` | Removes a key; gives whether it was there |
| `clear` | `()` | `void` | Removes every entry |
| `reserve` | `(unsigned long int: count)` | `void` | Makes room for that many entries |
| `keys` | `()` | `Vector<K>` | Every key |
| `values` | `()` | `Vector<V>` | Every value |

### `std::collections::UnorderedSet<T>` (class)

A set found by hash.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | |  | Its iterator type |
| `ReverseIterator` (type) | |  | Its reverse iterator type |
| `UnorderedSet(...)` | `()`<br>`(T...: items)` | — | An empty set, or from the given values |
| `size` | `()` | `unsigned long int` | How many values |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Iterator` | The first value, for `for` loops |
| `end` | `()` | `Iterator` | Past the last value |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last value, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `insert` | `(const T&: value)` | `bool` | Adds a value; gives whether it was new |
| `contains` | `(const T&: value)` | `bool` | Whether a value is there |
| `remove` | `(const T&: value)` | `bool` | Removes a value; gives whether it was there |
| `clear` | `()` | `void` | Removes every value |
| `to_vector` | `()` | `Vector<T>` | The values as a `Vector` |

### `std::collections::Map<K, V>` (class)

Keys to values, kept sorted by key.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | |  | Its iterator type |
| `ReverseIterator` (type) | |  | Its reverse iterator type |
| `Map(...)` | `()` | — | An empty map |
| `size` | `()` | `unsigned long int` | How many entries |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Iterator` | The first entry, for `for` loops |
| `end` | `()` | `Iterator` | Past the last entry |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last entry, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `insert` | `(const K&: key, const V&: value)` | `bool` | Adds a key and value if the key is missing; gives whether it did |
| `set` | `(const K&: key, const V&: value)` | `void` | Sets a key's value, adding it if needed |
| `operator[]` | `(const K&: key)` | `V&` | The value for `key`, adding a default one if it's missing |
| `at` | `(const K&: key)` | `V&` | The value for `key`; throws a `collection_error` when missing |
| `find` | `(const K&: key)` | `V*` | A pointer to the value, or `nullptr` |
| `get` | `(const K&: key, const V&: fallback)` | `V` | The value for `key`, or `fallback` |
| `contains` | `(const K&: key)` | `bool` | Whether `key` is there |
| `remove` | `(const K&: key)` | `bool` | Removes a key; gives whether it was there |
| `clear` | `()` | `void` | Removes every entry |
| `keys` | `()` | `Vector<K>` | Every key |
| `values` | `()` | `Vector<V>` | Every value |
| `first` | `()` | `Pair<K, V>&` | The entry with the smallest key |
| `last` | `()` | `Pair<K, V>&` | The entry with the largest key |
| `entry_at` | `(unsigned long int: index)` | `Pair<K, V>&` | The entry at a position in key order |
| `lower_bound` | `(const K&: key)` | `Iterator` | The first entry whose key isn't less than `key` |
| `upper_bound` | `(const K&: key)` | `Iterator` | The first entry whose key is greater than `key` |

### `std::collections::Set<T>` (class)

A sorted set.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `std::iterators::Tree<detail::TreeNode<T>, const T>` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Tree<detail::TreeNode<T>, const T, true>` | Its reverse iterator type |
| `Set(...)` | `()`<br>`(T...: items)` | — | An empty set, or from the given values |
| `size` | `()` | `unsigned long int` | How many values |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Iterator` | The first value, for `for` loops |
| `end` | `()` | `Iterator` | Past the last value |
| `rbegin` | `()` | `ReverseIterator` | An iterator at the last value, going backwards |
| `rend` | `()` | `ReverseIterator` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<ReverseIterator>` | A range that walks from the back |
| `insert` | `(const T&: value)` | `bool` | Adds a value; gives whether it was new |
| `contains` | `(const T&: value)` | `bool` | Whether a value is there |
| `remove` | `(const T&: value)` | `bool` | Removes a value; gives whether it was there |
| `clear` | `()` | `void` | Removes every value |
| `operator[]` | `(unsigned long int: index)` | `const T&` | The value at a position in sorted order |
| `index_of` | `(const T&: value)` | `unsigned long int` | A value's position in sorted order, or `std::npos` |
| `first` | `()` | `const T&` | The smallest value |
| `last` | `()` | `const T&` | The largest value |
| `lower_bound` | `(const T&: value)` | `Iterator` | The first value not less than `value` |
| `upper_bound` | `(const T&: value)` | `Iterator` | The first value greater than `value` |
| `to_vector` | `()` | `Vector<T>` | The values as a `Vector` |

### `std::collections::TrieMap<V>` (class)

String keys to values, stored by prefix for prefix search and suggestions.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `TrieMap(...)` | `()`<br>`(bool: ignore_case)` | — | An empty trie |
| `ignoring_case` (static) | `()` | `TrieMap` | An empty trie that ignores case |
| `ignores_case` | `()` | `bool` | Whether it ignores case |
| `size` | `()` | `unsigned long int` | How many keys |
| `empty` | `()` | `bool` | Whether it's empty |
| `clear` | `()` | `void` | Removes every key |
| `insert` | `(const string&: key, const V&: value)` | `bool` | Adds a key and value if the key is missing; gives whether it did |
| `set` | `(const string&: key, const V&: value)` | `bool` | Sets a key's value, adding it if needed |
| `find` | `(const string&: key)` | `V*`<br>`const V*` | A pointer to the value, or `nullptr` |
| `contains` | `(const string&: key)` | `bool` | Whether a key is there |
| `remove` | `(const string&: key)` | `bool` | Removes a key; gives whether it was there |
| `has_prefix` | `(const string&: prefix)` | `bool` | Whether any key starts with `prefix` |
| `count_prefix` | `(const string&: prefix)` | `unsigned long int` | How many keys start with `prefix` |
| `keys_with_prefix` | `(const string&: prefix, unsigned long int: limit)`<br>`(const string&: prefix)` | `Vector<string>` | The keys starting with `prefix` |
| `values_with_prefix` | `(const string&: prefix, unsigned long int: limit)`<br>`(const string&: prefix)` | `Vector<V>` | The values of keys starting with `prefix` |
| `keys` | `()` | `Vector<string>` | Every key |
| `complete` | `(const string&: prefix)` | `string` | `prefix` plus as much as every key starting with it shares, like a shell's Tab |
| `longest_prefix_of` | `(const string&: subject)` | `unsigned long int` | The length of the longest key `text` starts with, or `-1` if none does |
| `nearest` | `(const string&: word, unsigned long int: max_distance, unsigned long int: limit)`<br>`(const string&: word, unsigned long int: max_distance)` | `Vector<string>` | Keys within `max_distance` edits of `word`, closest first; at most `limit`, 10 by default |
| `nearest_distances` | `(const string&: word, unsigned long int: max_distance, unsigned long int: limit)` | `Vector<unsigned long int>` | How many edits away each of `nearest`'s keys is |
| `operator[]` | `(const string&: key)` | `V&` | The value for `key`, adding a default one if missing |
| `at` | `(const string&: key)` | `V&` | The value for `key`; throws when missing |
| `get` | `(const string&: key, const V&: fallback)` | `V` | The value for `key`, or `fallback` |
| `entries_with_prefix` | `(const string&: prefix)` | `Vector<Pair<string, V>>` | The keys and values starting with `prefix` |

### `std::collections::Trie` (class)

A set of strings stored by prefix.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Trie(...)` | `()`<br>`(bool: ignore_case)`<br>`(string...: words)` | — | An empty trie |
| `ignoring_case` (static) | `()` | `Trie` | An empty trie that ignores case |
| `ignores_case` | `()` | `bool` | Whether it ignores case |
| `size` | `()` | `unsigned long int` | How many keys |
| `empty` | `()` | `bool` | Whether it's empty |
| `clear` | `()` | `void` | Removes every key |
| `insert` | `(const string&: word)` | `bool` | Adds a key; gives whether it was new |
| `contains` | `(const string&: word)` | `bool` | Whether a key is there |
| `remove` | `(const string&: word)` | `bool` | Removes a key; gives whether it was there |
| `has_prefix` | `(const string&: prefix)` | `bool` | Whether any key starts with `prefix` |
| `count_prefix` | `(const string&: prefix)` | `unsigned long int` | How many keys start with `prefix` |
| `with_prefix` | `(const string&: prefix, unsigned long int: limit)`<br>`(const string&: prefix)` | `Vector<string>` | The keys starting with `prefix` |
| `words` | `()` | `Vector<string>` | Every key |
| `complete` | `(const string&: prefix)` | `string` | `prefix` plus as much as every key starting with it shares, like a shell's Tab |
| `longest_prefix_of` | `(const string&: subject)` | `unsigned long int` | The length of the longest key `text` starts with, or `-1` if none does |
| `nearest` | `(const string&: word, unsigned long int: max_distance, unsigned long int: limit)`<br>`(const string&: word, unsigned long int: max_distance)` | `Vector<string>` | Keys within `max_distance` edits of `word`, closest first; at most `limit`, 10 by default |
| `nearest_distances` | `(const string&: word, unsigned long int: max_distance, unsigned long int: limit)` | `Vector<unsigned long int>` | How many edits away each of `nearest`'s keys is |

### `std::collections::Cache<K, V>` (class)

A fixed-size map that forgets the least recently used entries.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Cache(...)` | `()`<br>`(unsigned long int: capacity)` | — | A cache holding up to `capacity` entries (256 by default; 0 means no limit) |
| `size` | `()` | `unsigned long int` | How many entries |
| `empty` | `()` | `bool` | Whether it's empty |
| `capacity` | `()` | `unsigned long int` | The most entries |
| `set_capacity` | `(unsigned long int: capacity)` | `void` | Changes the most entries, forgetting the oldest if needed |
| `put` | `(const K&: key, const V&: value)` | `void` | Sets a key's value, forgetting the least recently used entry when full |
| `find` | `(const K&: key)` | `V*` | A pointer to the value (marking it used), or `nullptr` |
| `peek` | `(const K&: key)` | `const V*` | A pointer to the value without marking it used, or `nullptr` |
| `get` | `(const K&: key, const V&: fallback)` | `V` | The value for `key`, or `fallback` |
| `get_or_add` | `(const K&: key, std::Supplier<V>: make)` | `V&` | The value; if missing, `make()` makes it and it's added |
| `get_or_compute` | `(const K&: key, std::Transform<K, V>: make)` | `V&` | The value; if missing, `make(key)` makes it and it's added |
| `contains` | `(const K&: key)` | `bool` | Whether `key` is there |
| `remove` | `(const K&: key)` | `bool` | Removes a key |
| `clear` | `()` | `void` | Removes every entry |
| `hits` | `()` | `unsigned long int` | How many lookups found their key |
| `misses` | `()` | `unsigned long int` | How many lookups didn't |
| `evictions` | `()` | `unsigned long int` | How many entries were forgotten to make room |
| `hit_rate` | `()` | `double` | Hits as a share of lookups |
| `reset_stats` | `()` | `void` | Sets the counts back to zero |
| `keys` | `()` | `Vector<K>` | The keys, most recently used first |
| `values` | `()` | `Vector<V>` | The values, most recently used first |

### `std::collections::OrderedMap<K, V>` (class)

Keys to values, kept in the order they were added.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `Pair<K, V>*` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Pointer<Pair<K, V>, true>` | Its reverse iterator type |
| `OrderedMap(...)` | `()` | — | An empty map |
| `size` | `()` | `unsigned long int` | How many entries |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Pair<K, V>*`<br>`const Pair<K, V>*` | The first entry, for `for` loops |
| `end` | `()` | `Pair<K, V>*`<br>`const Pair<K, V>*` | Past the last entry |
| `rbegin` | `()` | `std::iterators::Pointer<Pair<K, V>, true>` | An iterator at the last entry, going backwards |
| `rend` | `()` | `std::iterators::Pointer<Pair<K, V>, true>` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<Pair<K, V>, true>>` | A range that walks from the back |
| `insert` | `(const K&: key, const V&: value)` | `bool` | Adds a key and value if the key is missing; gives whether it did |
| `set` | `(const K&: key, const V&: value)` | `void` | Sets a key's value, adding it if needed |
| `operator[]` | `(const K&: key)` | `V&` | The value for `key`, adding a new key at the end if it's missing |
| `at` | `(const K&: key)` | `V&`<br>`const V&` | The value for `key`; throws a `collection_error` when missing |
| `find` | `(const K&: key)` | `V*` | A pointer to the value, or `nullptr` |
| `get` | `(const K&: key, const V&: fallback)` | `V` | The value for `key`, or `fallback` |
| `contains` | `(const K&: key)` | `bool` | Whether `key` is there |
| `index_of` | `(const K&: key)` | `unsigned long int` | A key's position, or `std::npos` |
| `entry` | `(unsigned long int: i)` | `Pair<K, V>&`<br>`const Pair<K, V>&` | The entry at a position |
| `remove` | `(const K&: key)` | `bool` | Removes a key; gives whether it was there |
| `pop` | `(const K&: key)` | `V` | Removes a key and gives back its value |
| `pop_last` | `()` | `Pair<K, V>` | Removes and gives back the last entry |
| `pop_first` | `()` | `Pair<K, V>` | Removes and gives back the first entry |
| `move_to_end` | `(const K&: key)` | `void` | Moves a key to the end |
| `move_to_front` | `(const K&: key)` | `void` | Moves a key to the front |
| `first` | `()` | `const Pair<K, V>&` | The first entry |
| `last` | `()` | `const Pair<K, V>&` | The last entry |
| `clear` | `()` | `void` | Removes every entry |
| `keys` | `()` | `Vector<K>` | Every key |
| `values` | `()` | `Vector<V>` | Every value |
| `items` | `()` | `Vector<Pair<K, V>>` | Every entry as a pair |
| `update` | `(const OrderedMap&: other)` | `void` | Sets every key of another map |
| `operator==` | `(const OrderedMap&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const OrderedMap&: other)` | `bool` | True when the two differ |

### `std::collections::OrderedSet<T>` (class)

A set kept in the order values were added.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `const T*` | Its iterator type |
| `ReverseIterator` (type) | | `std::iterators::Pointer<const T, true>` | Its reverse iterator type |
| `OrderedSet(...)` | `()`<br>`(T...: items)` | — | An empty set, or from the given values |
| `size` | `()` | `unsigned long int` | How many values |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `const T*` | The first value, for `for` loops |
| `end` | `()` | `const T*` | Past the last value |
| `rbegin` | `()` | `std::iterators::Pointer<const T, true>` | An iterator at the last value, going backwards |
| `rend` | `()` | `std::iterators::Pointer<const T, true>` | An iterator before the first |
| `backwards` | `()` | `std::iterators::Range<std::iterators::Pointer<const T, true>>` | A range that walks from the back |
| `insert` | `(const T&: value)` | `bool` | Adds a value; gives whether it was new |
| `contains` | `(const T&: value)` | `bool` | Whether a value is there |
| `index_of` | `(const T&: value)` | `unsigned long int` | A value's position, or `std::npos` |
| `operator[]` | `(unsigned long int: i)` | `const T&` | The value at a position |
| `remove` | `(const T&: value)` | `bool` | Removes a value; gives whether it was there |
| `pop_last` | `()` | `T` | Removes and gives back the last value |
| `clear` | `()` | `void` | Removes every value |
| `to_vector` | `()` | `Vector<T>` | The values as a `Vector` |
| `union_with` | `(const OrderedSet&: other)` | `OrderedSet` | The values in either set |
| `intersect_with` | `(const OrderedSet&: other)` | `OrderedSet` | The values in both sets |
| `except` | `(const OrderedSet&: other)` | `OrderedSet` | The values not in `other` |
| `is_subset_of` | `(const OrderedSet&: other)` | `bool` | Whether every value is in `other` |
| `operator==` | `(const OrderedSet&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const OrderedSet&: other)` | `bool` | True when the two differ |

### `std::collections::Counter<T>` (class)

Counts how many times each value appears.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Counter(...)` | `()`<br>`(T...: items)` | — | An empty counter |
| `of` (static) | `(iterable<T>: items)` | `Counter` | A counter of the given values |
| `size` | `()` | `unsigned long int` | How many distinct values |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `const Pair<T, unsigned long int>*` | The first entry, for `for` loops |
| `end` | `()` | `const Pair<T, unsigned long int>*` | Past the last entry |
| `add` | `(const T&: item)`<br>`(const T&: item, unsigned long int: times)` | `unsigned long int` | Adds one (or `n`) to a value's count |
| `add_all` | `(iterable<T>: items)` | `void` | Adds one for each value in a collection |
| `subtract` | `(const T&: item, unsigned long int: times = 1)` | `unsigned long int` | Takes from a value's count |
| `set` | `(const T&: item, unsigned long int: times)` | `void` | Sets a value's count |
| `count` | `(const T&: item)` | `unsigned long int` | A value's count, 0 when missing |
| `operator[]` | `(const T&: item)` | `unsigned long int` | A value's count |
| `contains` | `(const T&: item)` | `bool` | Whether a value has been counted |
| `remove` | `(const T&: item)` | `bool` | Forgets a value |
| `clear` | `()` | `void` | Forgets everything |
| `total` | `()` | `unsigned long int` | The sum of every count |
| `most_common` | `()`<br>`(unsigned long int: n)` | `Vector<Pair<T, unsigned long int>>` | Every value (or the `n` most common) with its count, most common first |
| `least_common` | `(unsigned long int: n)` | `Vector<Pair<T, unsigned long int>>` | The least common values with their counts |
| `elements` | `()` | `Vector<T>` | Every value repeated as many times as its count |
| `keys` | `()` | `Vector<T>` | Every value counted |
| `drop_zeros` | `()` | `unsigned long int` | Forgets values whose count is 0 or less |
| `merge` | `(const Counter&: other)` | `void` | Adds another counter's counts |
| `operator==` | `(const Counter&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Counter&: other)` | `bool` | True when the two differ |

### `std::collections::DefaultMap<K, V>` (class)

A map that makes a default value for a missing key.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Iterator` (type) | | `UnorderedMap<K, V>::Iterator` | Its iterator type |
| `ReverseIterator` (type) | | `UnorderedMap<K, V>::ReverseIterator` | Its reverse iterator type |
| `DefaultMap(...)` | `()`<br>`(function() -> V: make)`<br>`(const V&: value)` | — | An empty map whose missing keys get `make()`'s value |
| `size` | `()` | `unsigned long int` | How many entries |
| `empty` | `()` | `bool` | Whether it's empty |
| `begin` | `()` | `Iterator` | The first entry, for `for` loops |
| `end` | `()` | `Iterator` | Past the last entry |
| `operator[]` | `(const K&: key)` | `V&` | The value for `key`, making a default one if it's missing |
| `at` | `(const K&: key)` | `V&` | The value for `key`; throws a `collection_error` when missing |
| `get` | `(const K&: key, const V&: fallback)` | `V` | The value for `key`, or the default without adding it |
| `find` | `(const K&: key)` | `V*` | A pointer to the value, or `nullptr` |
| `set` | `(const K&: key, const V&: value)` | `void` | Sets a key's value, adding it if needed |
| `contains` | `(const K&: key)` | `bool` | Whether `key` is there |
| `remove` | `(const K&: key)` | `bool` | Removes a key; gives whether it was there |
| `clear` | `()` | `void` | Removes every entry |
| `keys` | `()` | `Vector<K>` | Every key |
| `values` | `()` | `Vector<V>` | Every value |

### `std::collections::Bitset<N>` (class)

A fixed-size set of bits.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `word_type` (type) | | `std::hardware_uint64` | The integer type the bits are kept in |
| `word_count` (field) | | `static constexpr unsigned long int` | How many words |
| `Bitset(...)` | `()`<br>`(unsigned long int...: on)` | — | All bits off, or the bits given |
| `from_mask` (static) | `(std::hardware_uint64: mask)` | `Bitset` | Bits from a raw integer |
| `from_string` (static) | `(const string&: bits)` | `Bitset` | Bits from text of `0`s and `1`s |
| `size` (static) | `()` | `unsigned long int` | How many bits |
| `test` | `(unsigned long int: index)` | `bool` | Whether a bit is on |
| `is_on` | `(unsigned long int: index)` | `bool` | Whether a bit is on |
| `is_off` | `(unsigned long int: index)` | `bool` | Whether a bit is off |
| `operator[]` | `(unsigned long int: index)` | `bool` | Whether a bit is on |
| `set` | `(unsigned long int: index)`<br>`(unsigned long int: index, bool: on)` | `Bitset&` | Turns a bit on, or on or off |
| `clear` | `(unsigned long int: index)` | `Bitset&` | Turns a bit off |
| `toggle` | `(unsigned long int: index)` | `Bitset&` | Flips a bit |
| `set_all` | `()` | `Bitset&` | Turns every bit on |
| `clear_all` | `()` | `Bitset&` | Turns every bit off |
| `toggle_all` | `()` | `Bitset&` | Flips every bit |
| `count` | `()` | `unsigned long int` | How many bits are on |
| `empty` | `()` | `bool` | Whether none are on |
| `full` | `()` | `bool` | Whether all are on |
| `has_any` | `(const Bitset&: other)` | `bool` | Whether any of the given bits is on |
| `has_all` | `(const Bitset&: other)` | `bool` | Whether all of the given bits are on |
| `has_none` | `(const Bitset&: other)` | `bool` | Whether none of the given bits is on |
| `includes` | `(const Bitset&: other)` | `bool` | Whether every bit of `other` is on here |
| `is_subset_of` | `(const Bitset&: other)` | `bool` | Whether every bit here is on in `other` |
| `find_first` | `()` | `unsigned long int` | The first bit that's on, or `std::npos` |
| `find_next` | `(unsigned long int: after)` | `unsigned long int` | The next bit that's on after `index`, or `std::npos` |
| `find_from` | `(unsigned long int: start)` | `unsigned long int` | The first bit that's on at or after `index`, or `std::npos` |
| `begin` | `()` | `Step` | The first bit that's on, for `for` loops |
| `end` | `()` | `Step` | Past the last bit |
| `to_mask` | `()` | `std::hardware_uint64` | The bits as a raw integer |
| `to_string` | `()` | `string` | The bits as `0`s and `1`s |
| `operator==` | `(const Bitset&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Bitset&: other)` | `bool` | True when the two differ |
| `operator\|=` | `(const Bitset&: other)` | `Bitset&` | `a \|= b` is `a = a \| b` |
| `operator&=` | `(const Bitset&: other)` | `Bitset&` | `a &= b` is `a = a & b` |
| `operator^=` | `(const Bitset&: other)` | `Bitset&` | `a ^= b` is `a = a ^ b` |
| `operator-=` | `(const Bitset&: other)` | `Bitset&` | `a -= b` is `a = a - b` |
| `operator\|` | `(const Bitset&: other)` | `Bitset` | Union |
| `operator&` | `(const Bitset&: other)` | `Bitset` | The bits in both |
| `operator^` | `(const Bitset&: other)` | `Bitset` | The bits in exactly one |
| `operator-` | `(const Bitset&: other)` | `Bitset` | The bits of the left without the right |
| `operator~` | `()` | `Bitset` | Every bit flipped |
| `operator<<=` | `(unsigned long int: shift)` | `Bitset&` | `a <<= b` is `a = a << b` |
| `operator>>=` | `(unsigned long int: shift)` | `Bitset&` | `a >>= b` is `a = a >> b` |
| `operator<<` | `(unsigned long int: shift)` | `Bitset` | Shifted towards the high bits |
| `operator>>` | `(unsigned long int: shift)` | `Bitset` | Shifted towards the low bits |

### `std::collections::Bitset::Step` (class)

The iterator a `for` loop over a `Bitset` uses.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `owner` (field) | | `const Bitset*` | The bitset |
| `at` (field) | | `unsigned long int` | The current bit |
| `Step(...)` | `(const Bitset*: o, unsigned long int: a)` | — | An iterator at a bit |
| `operator!=` | `(const Step&: other)` | `bool` | True when the two differ |
| `operator++` | `()` | `Step&` | Steps to the next bit that's on |
| `operator*` | `()` | `unsigned long int` | The current bit's index |

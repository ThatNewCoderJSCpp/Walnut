# memory

`memory` has the smart pointers `UniquePtr`, `SharedPtr` and `WeakPtr`, which own objects made with `new` and delete them when they're no longer used, their array forms `UniqueArray` and `SharedArray`, and `Arena`, a fast allocator for many objects that are thrown away together, such as the nodes of a tree built for one frame or one request. Making an object in an arena is a bump of a pointer, and `reset()` frees everything at once; it's Fizmo's `fizmo::Arena`.

```walnut
import module.memory
```

Everything is in the namespace `std::memory`.

## Contents

1. [Smart pointers](#smart-pointers)
2. [UniquePtr](#uniqueptr)
3. [SharedPtr](#sharedptr)
4. [UniqueArray and SharedArray](#uniquearray-and-sharedarray)
5. [WeakPtr](#weakptr)
6. [EnableSharedFromThis](#enablesharedfromthis)
7. [Arenas](#arenas)
8. [Tracking memory](#tracking-memory)
9. [Copying and moving items](#copying-and-moving-items)
10. [Errors](#errors)

## Smart pointers

A smart pointer owns an object and deletes it at the right time, so the program doesn't need `delete`:
- `UniquePtr<T>` is the only owner. It deletes the object when it goes out of scope, and it can't be copied, only moved to a new owner.
- `SharedPtr<T>` shares ownership. Copies point to the same object, which is deleted when the last copy is gone.
- `WeakPtr<T>` watches an object owned by `SharedPtr`s without keeping it alive. It is how two objects can point to each other without keeping each other alive forever.

```walnut
import module.memory
import module.io

using namespace std::memory;

class Shape {
public:
    function name() const virtual -> string {
        return "shape";
    } end function name
} end class Shape

class Circle inherits Shape {
public:
    float: radius = 1.0;
    constructor(float: r) : radius = r { }
    function name() const override -> string {
        return "circle";
    } end function name
} end class Circle

function main() -> int {
    UniquePtr<Circle>: c = make_unique<Circle>(2.0);
    UniquePtr<Shape>: s = std::move(c);
    std::io::println(s->name(), " ", c.valid());

    SharedPtr<Circle>: a = make_shared<Circle>(3.0);
    SharedPtr<Shape>: b = a;
    WeakPtr<Circle>: w = a;
    std::io::println(b->name(), " ", a.use_count(), " ", a->radius);
    a.reset();
    b.reset();
    std::io::println(w.expired(), " ", w.lock().valid());
    return 0;
} end function main
```

This prints `circle 0`, `circle 2 3` and `1 0`. Both circles are deleted on the way: the second one by `b.reset()`, and the first one when `s` goes out of scope.

- **Base classes.** A smart pointer to a class converts to a smart pointer to one of its base classes, as above. Deleting through a base class pointer runs the right destructor, because a class with virtual methods has a virtual destructor. `static_pointer_cast<U>(p)` and `dynamic_pointer_cast<U>(p)` convert a `SharedPtr` to a derived class; `dynamic_pointer_cast` checks the object's real type and gives an empty pointer when it doesn't match.
- **Checked.** `*p` and `p->` on an empty smart pointer throw a [`std::errors::pointer_error`](#errors) instead of crashing.
- **Threads.** The counts that `SharedPtr` and `WeakPtr` keep are atomic, so copies of one `SharedPtr` can be made, dropped and locked from several threads at once. The object itself isn't protected; use a [`Mutex`](threading.md) for that.
- **Arrays.** [`UniqueArray<T>` and `SharedArray<T>`](#uniquearray-and-sharedarray) own an array made with `new T[n]` and free it with `delete[]`. An [`Arena`](#arenas) makes arrays too, with `make_array`. For an array that grows, use a [`Vector`](collections.md).

## UniquePtr

| Written | Does |
|---|---|
| `make_unique<T>(args...)` | Makes a `T` with `new T(args...)` and gives a `UniquePtr<T>` that owns it |
| `UniquePtr<T>: p;` | An empty pointer |
| `UniquePtr<T>(raw)` | Takes over a `T*` made with `new` |
| `UniquePtr<T>: q = std::move(p);`, `q = std::move(p);` | Moves ownership to `q`; `p` becomes empty. Copying is an error |
| `UniquePtr<Base>: b = std::move(p);` | Moves ownership into a pointer to a base class. A named `UniquePtr` has to be moved; a temporary such as `make_unique<Derived>()` converts on its own |
| `*p`, `p->member`, `p.value()` | The object |
| `get()` | The plain `T*`, or `nullptr`. It still belongs to the `UniquePtr` |
| `release()` | Gives up ownership and returns the `T*` as [`owned T*`](../../documentation.md#safe-code), which the caller must now delete (safe code can) |
| `reset()`, `reset(raw)` | Deletes the object, and takes over `raw` if given |
| `swap(other)` | Swaps the two objects |
| `valid()`, `empty()`, `if (p)` | Whether it points to an object |
| `==` | Whether two pointers point to the same object |

## SharedPtr

| Written | Does |
|---|---|
| `make_shared<T>(args...)` | Makes a `T` with `new T(args...)` and gives a `SharedPtr<T>` that owns it |
| `SharedPtr<T>: p;` | An empty pointer |
| `SharedPtr<T>(raw)` | Takes over a `T*` made with `new` |
| `SharedPtr<T>(std::move(unique))` | Takes over the object of a `UniquePtr<T>` |
| `SharedPtr<T>: q = p;` | Another owner of the same object |
| `SharedPtr<Base>: b = p;` | Another owner, as a pointer to a base class |
| `SharedPtr<T>(owner, raw)` | A pointer to `raw` (often a member of the owned object) that keeps `owner`'s object alive |
| `*p`, `p->member`, `p.value()`, `get()` | The object, or the plain `T*` |
| `use_count()` | How many `SharedPtr`s own the object; 0 for an empty pointer |
| `unique()` | Whether this is the only owner |
| `reset()`, `reset(raw)` | Stops owning the object (deleting it if this was the last owner), and takes over `raw` if given |
| `swap(other)`, `valid()`, `empty()`, `if (p)`, `==` | As for `UniquePtr` |
| `same_owner(other)`, `owner_before(other)` | Whether two pointers share ownership of the same object, and an order on owners for sorting |
| `static_pointer_cast<U>(p)`, `dynamic_pointer_cast<U>(p)` | `p` as a `SharedPtr<U>`, sharing ownership with `p` |

## UniqueArray and SharedArray

`UniqueArray<T>` and `SharedArray<T>` are `UniquePtr` and `SharedPtr` for an array: they own memory made with `new T[n]`, remember its size, check every index, and free it with `delete[]`. A `UniqueArray` has one owner and can only be moved; copies of a `SharedArray` share the array, which is freed when the last copy is gone. Their counts are atomic, as for `SharedPtr`.

```walnut
import module.memory
import module.collections
import module.io

using namespace std::memory;

safe function main() -> int {
    UniqueArray<int>: a = make_unique_array<int>(4, 7);
    a[1] = 3;
    int: sum = 0;
    for (int: x in a) {
        sum += x;
    }
    SharedArray<string>: names = make_shared_array<string>(2, static_cast<string>("hi"));
    SharedArray<string>: also = names;
    also[1] = "yo";
    std::collections::DynamicArray<int>: d;
    d.push_back(5);
    UniqueArray<int>: taken = unique_array_from(d);
    std::io::println(sum, " ", names[1], " ", names.use_count(), " ", taken[0], " ", d.size());
    return 0;
} end function main
```

This prints `24 yo 2 5 0`. It's all [safe code](../../documentation.md#safe-code): nothing has to be freed by hand.

| Written | Does |
|---|---|
| `make_unique_array<T>(n)`, `make_shared_array<T>(n)` | `n` elements made with `T()` (numbers start at 0) |
| `make_unique_array<T>(n, fill)`, `make_shared_array<T>(n, fill)` | `n` copies of `fill` |
| `make_unique_array<T>(vector)`, `make_shared_array<T>(vector)` | A copy of a `Vector`'s elements |
| `unique_array_from(c)`, `shared_array_from(c)` | Takes the elements of a `DynamicArray`, `SmallVector` or `Vector` and leaves it empty. For the first two it is [`release()`](collections.md#fizmo-array-extras) with the result put straight into an owner, so safe code can use it |
| `UniqueArray<T>(raw, n)`, `SharedArray<T>(raw, n)` | Take over `n` elements made with `new T[n]` |
| `SharedArray<T>(std::move(unique))` | Takes over a `UniqueArray<T>` |
| `a[i]`, `at(i)`, `front()`, `back()` | An element; an index outside the array throws a [`pointer_error`](#errors) |
| `size()`, `empty()`, `valid()`, `if (a)` | The element count, whether it is 0, and whether it owns an array |
| `for (x in a)`, `begin()`, `end()`, `data()`, `get()` | The elements, or the plain `T*` (which still belongs to the owner) |
| `to_vector()` | A copy as a `Vector` |
| `release()` (`UniqueArray`) | Gives up ownership and returns the `T*` as `owned[] T*`, which the caller must free with `delete[]` (safe code can) |
| `reset()`, `reset(raw, n)` | Frees the array (for `SharedArray`, stops sharing it), and takes over `raw` if given |
| `swap(other)`, `==` | Swaps two owners; whether two owners hold the same array |
| `use_count()`, `unique()` (`SharedArray`) | How many `SharedArray`s share the array, and whether this is the only one |

There is no weak form of `SharedArray`; use `SharedPtr<Vector<T>>` with a `WeakPtr` when something needs to watch an array without keeping it alive.

## WeakPtr

A `WeakPtr<T>` is made from a `SharedPtr<T>` (`WeakPtr<T>: w = p;`) and doesn't count as an owner. To use the object, `lock()` it, which gives a `SharedPtr<T>` that is empty if the object is already gone. A `WeakPtr` converts to a `WeakPtr` of a base class, like the other pointers.

| Method | Does |
|---|---|
| `lock()` | A `SharedPtr<T>` to the object, or an empty one |
| `expired()` | Whether the object is gone |
| `use_count()` | How many `SharedPtr`s own the object |
| `reset()`, `swap(other)` | Stops watching, or swaps with another `WeakPtr` |

```walnut
import module.memory
import module.io

using namespace std::memory;

class Parent;

class Child {
public:
    WeakPtr<Parent>: parent;
} end class Child

class Parent {
public:
    SharedPtr<Child>: child;
    destructor() {
        std::io::println("parent deleted");
    }
} end class Parent

function main() -> int {
    SharedPtr<Parent>: p = make_shared<Parent>();
    p->child = make_shared<Child>();
    p->child->parent = p;
    std::io::println(p.use_count(), " ", p->child->parent.lock().valid());
    return 0;
} end function main
```

This prints `1 1` and then `parent deleted`. If `parent` were a `SharedPtr`, the parent and child would keep each other alive and neither would be deleted.

## EnableSharedFromThis

A method sometimes needs a `SharedPtr` to its own object, to hand to someone else. A class that inherits `EnableSharedFromThis<Self>` gets `shared_from_this()`, which gives a `SharedPtr` sharing ownership with the ones that already own the object, and `weak_from_this()`, which gives a `WeakPtr`.

```walnut
import module.memory
import module.io

using namespace std::memory;

class Task inherits EnableSharedFromThis<Task> {
public:
    function handle() -> SharedPtr<Task> {
        return shared_from_this();
    } end function handle
} end class Task

function main() -> int {
    SharedPtr<Task>: t = make_shared<Task>();
    SharedPtr<Task>: h = t->handle();
    std::io::println(t.use_count(), " ", h == t);
    return 0;
} end function main
```

This prints `2 1`. Calling `shared_from_this()` on an object that no `SharedPtr` owns, such as a plain `Task: t;`, throws a `pointer_error`.

## Arenas

### A first example

```walnut
import module.memory
import module.io

using std::memory::Arena;
using std::memory::ArenaPtr;
using std::memory::ArenaArray;

struct Node {
    int: value = 0;
    string: name = "";
} end struct Node

function main() -> int {
    Arena: arena;
    ArenaPtr<Node>: first = arena.make(Node{1, "one"});
    ArenaPtr<Node>: second = arena.make<Node>();
    second->value = 2;
    ArenaArray<int>: numbers = arena.make_array<int>(4, 10);
    numbers[1] = 5;
    int: total = 0;
    for (int: n in numbers) {
        total += n;
    }
    std::io::println(first->name, " ", second->value, " ", total, " ", arena.object_count());
    arena.reset();
    std::io::println(first.valid(), " ", first.expired(), " ", arena.object_count());
    return 0;
} end function main
```

This prints `one 2 35 6` and then `0 1 0`.

### Arena

| Written | Does |
|---|---|
| `Arena: a;`, `Arena(block_size)`, `Arena(block_size, max_block_size, thread_safe)` | Makes an arena. It takes memory from the system in blocks, 64 KB at first, doubling up to 16 MB by default. A thread-safe arena can be used from several threads at once |
| `make<T>()`, `make(value)` | Makes an object in the arena, empty or as a copy of `value`, and gives an `ArenaPtr<T>` to it |
| `make_array<T>(count)`, `make_array(count, fill)`, `make_array(vector)` | Makes an array in the arena, and gives an `ArenaArray<T>` |
| `reset()`, `clear()` | Destroys everything made in the arena and frees it for reuse. Every pointer and array from before becomes expired |
| `reserve(bytes)` | Makes sure that much memory is ready, so the next allocations don't need new blocks |
| `shrink_to_fit()` | Gives back blocks that aren't in use |
| `owns(ptr)` | Whether a pointer was made by this arena |
| `bytes_used()`, `bytes_reserved()`, `object_count()`, `block_count()`, `handle_count()` | Statistics: bytes in use and held, objects alive, blocks, and how many `ArenaPtr`s and `ArenaArray`s still refer to the arena |
| `generation()` | How many times the arena has been reset, plus 1 |
| `block_size()`, `max_block_size()`, `thread_safe()` | The settings it was made with |

Copies of an `Arena` variable are the same arena, and `==` checks for that. The memory is freed when the last copy, and the last pointer into it, is gone.

### ArenaPtr and ArenaArray

An `ArenaPtr<T>` points to one object in an arena. `p->field`, `*p` and `p.value()` reach the object. `ArenaPtr` remembers which reset of its arena it belongs to, so after `reset()` it is expired, and using it throws a [`std::errors::arena_error`](#errors) instead of reading freed memory.

| Method | Gives |
|---|---|
| `valid()`, `if (p)` | Whether it points to a live object |
| `expired()` | Whether its arena was reset since it was made |
| `get()` | A plain `T*`, or `nullptr` when it isn't valid |
| `reset()` | Makes it empty |
| `same_arena(other)`, `==` | Whether two pointers come from the same arena, or point to the same object |
| `generation()`, `use_count()` | The arena generation it belongs to, and how many pointers and arrays (plus the arena itself) share the arena's memory |

An `ArenaArray<T>` is a fixed-size array in an arena. It has `size()`, `empty()`, `valid()`, `expired()`, `[]`, `at`, `front`, `back`, `element(i)` (an `ArenaPtr<T>` to one element), `data()` (a `T*`), `to_vector()`, and `begin()`/`end()`, so `for (T: x in array)` works. Indexes are checked: one out of range, or any use after a reset, throws an `arena_error`.

## Tracking memory

These functions let a program look at its own memory while it runs, the way Python's `gc` and `tracemalloc` modules do. They report on objects made with `new` (including the ones smart pointers own), and only have something to report when the program is built with a [safety option](../../documentation.md#safety-checks) that records allocations: `--leak-check`, `--check-bounds`, `--check-null`, `--safe` or `--gc`.

```walnut
import module.io
import module.memory

struct Node {
    int: value;
    Node*: next;
} end struct Node

function main() -> int {
    Node*: a = new Node();
    Node*: b = new Node();
    std::io::println(std::memory::live_objects(), " objects, ", std::memory::live_bytes(), " bytes");
    std::io::print(std::memory::allocation_report());
    delete a;
    delete b;
    std::io::println(std::memory::live_objects(), " left, peak ", std::memory::peak_bytes(), " bytes");
    return 0;
} end function main
```

With `walnut run --leak-check nodes.wal` this prints:

```
2 objects, 64 bytes
2 objects (64 bytes) made with new are alive
  nodes.wal:10: new Node (32 bytes)
  nodes.wal:11: new Node (32 bytes)
0 left, peak 64 bytes
```

| Function | Gives |
|---|---|
| `tracking_allocations()` | Whether this build records allocations, so the functions below have answers |
| `live_objects()`, `live_bytes()` | How many objects made with `new` are alive now, and their size |
| `peak_bytes()` | The most memory from `new` alive at once so far |
| `allocations_made()` | How many times `new` has run so far |
| `allocation_report()` | A `string` listing the live objects grouped by the line that made them, the same as the leak report at the end of a `--leak-check` run; empty when nothing is recorded |
| `gc_running()` | Whether the program was built with `--gc` |
| `collect_garbage()` | Runs the garbage collector now and gives how many objects it freed; `0` without `--gc` |

- When nothing is recorded, the numbers are `std::npos`.
- With `--gc` alone, `live_objects()` and `live_bytes()` count every block the collector looks after, including ones the library made, and `peak_bytes()` and `allocations_made()` are `std::npos`; add `--leak-check` for the full picture.
- Objects in an [`Arena`](#arenas) aren't made with `new`, so they aren't counted; the arena's own `bytes_used()` and `object_count()` report them.

## Copying and moving items

`memmove` and `memcopy` copy a run of items from one place to another, like C's functions of the same names. The count is in items, not bytes, so the size of the type is taken care of.

| Function | Does |
|---|---|
| `memmove(to, source, count)` | Copies `count` items from the pointer `source` to the pointer `to`, and gives back `to`. The two ranges may overlap: it copies as if through a separate buffer, so shifting items along inside one array works |
| `memcopy(to, source, count)` | The same for ranges that don't overlap. It checks, and stops the program with an error if they do, instead of quietly mixing up the items the way C's `memcpy` can. `memcpy` is the same function under C's name |
| `memmove(to, to_start, source, source_start, count)` | Copies items between two `std::collections::Vector`s (or within one), checking that both ranges fit; a range that doesn't fit throws `std::errors::pointer_error` |
| `memcopy(to, to_start, source, source_start, count)` | The same, for ranges that don't overlap |

```walnut
import module.memory

std::collections::Vector<int>: v = { 0, 1, 2, 3, 4, 5, 6, 7 };
std::memory::memmove(v, 2, v, 0, 5);
```

That leaves `v` as `0 1 0 1 2 3 4 7`. Use `memmove` unless you know the ranges are separate; `memcopy` is only a little faster, since it can copy front to back without checking which way round the ranges are. Plain-data types (numbers, and classes made of them) are copied byte for byte; anything else is copied item by item with its copy assignment, so a `string` or a class with a pointer inside stays correct. A negative count or a null pointer with a count above zero stops the program with an error.

## Errors

`std::errors::pointer_error` is thrown for `*`, `->` or `value()` on an empty `UniquePtr` or `SharedPtr`, and for `shared_from_this()` on an object that no `SharedPtr` owns.

`std::errors::arena_error` is thrown for a pointer or array used after its arena was reset, an empty pointer, an index out of range, a negative array size, and a block size under 64 bytes. Its `what()` (or its `message` field) says which.

## Reference

Every public name in `memory`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::errors::arena_error` (class)

Thrown when an `ArenaPtr` or `ArenaArray` is used after its arena was reset, or an arena gets a bad size.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `arena_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::errors::pointer_error` (class)

Thrown for an empty smart pointer that's used, or an index outside a `UniqueArray` or `SharedArray`

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `message` (field) | | `string` | What went wrong |
| `pointer_error(...)` | `(string: m)` | — | Makes the error with its message |
| `what` | `()` | `string` | The message |

### `std::memory`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `make_unique<T, Ts>` | `(Ts&&...: args)` | `UniquePtr<T>` | Makes a `T` from the arguments and gives a `UniquePtr` that owns it |
| `make_shared<T, Ts>` | `(Ts&&...: args)` | `SharedPtr<T>` | Makes a `T` from the arguments and gives a `SharedPtr` that owns it |
| `make_unique_array<T>` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: fill)`<br>`(const std::collections::Vector<T>&: values)` | `UniqueArray<T>` | Makes `count` elements, default or copies of `fill`, owned by a `UniqueArray` |
| `make_shared_array<T>` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: fill)`<br>`(const std::collections::Vector<T>&: values)` | `SharedArray<T>` | Makes `count` elements, default or copies of `fill`, owned by a `SharedArray` |
| `unique_array_from<T>` | `(std::collections::DynamicArray<T>&: source)`<br>`(std::collections::SmallVector<T, N>&: source)`<br>`(std::collections::Vector<T>&: source)` | `UniqueArray<T>` | A `UniqueArray` with copies of a collection's elements |
| `shared_array_from<T>` | `(std::collections::DynamicArray<T>&: source)`<br>`(std::collections::SmallVector<T, N>&: source)`<br>`(std::collections::Vector<T>&: source)` | `SharedArray<T>` | A `SharedArray` with copies of a collection's elements |
| `static_pointer_cast<U, T>` | `(const SharedPtr<T>&: p)` | `SharedPtr<U>` | The same object as a `SharedPtr<U>`, sharing ownership, without a check |
| `dynamic_pointer_cast<U, T>` | `(const SharedPtr<T>&: p)` | `SharedPtr<U>` | The same object as a `SharedPtr<U>` if it really is a `U`, otherwise an empty pointer |
| `gc_running` | `()` | `bool` | Whether the program was built with `--gc` |
| `tracking_allocations` | `()` | `bool` | Whether this build records allocations, so the functions below have answers |
| `collect_garbage` | `()` | `unsigned long int` | Runs the garbage collector now and gives how many objects it freed; 0 without `--gc` |
| `live_objects` | `()` | `unsigned long int` | How many objects made with `new` are alive now |
| `live_bytes` | `()` | `unsigned long int` | The size of the objects made with `new` that are alive now |
| `peak_bytes` | `()` | `unsigned long int` | The most memory from `new` alive at once so far |
| `allocations_made` | `()` | `unsigned long int` | How many times `new` has run so far |
| `allocation_report` | `()` | `string` | The live objects grouped by the line that made them, like the `--leak-check` report |
| `memmove<T>` | `(T*: to, const T*: source, unsigned long int: count)`<br>`(std::collections::Vector<T>&: to, unsigned long int: to_start, const std::collections::Vector<T>&: source, unsigned long int: source_start, unsigned long int: count)` | `T*`<br>`void` | Copies `count` items from `source` to `to`, which may overlap, and gives back `to` |
| `memcopy<T>` | `(T*: to, const T*: source, unsigned long int: count)`<br>`(std::collections::Vector<T>&: to, unsigned long int: to_start, const std::collections::Vector<T>&: source, unsigned long int: source_start, unsigned long int: count)` | `T*`<br>`void` | Copies `count` items between ranges that must not overlap; overlapping stops the program with an error |
| `memcpy<T>` | `(T*: to, const T*: source, unsigned long int: count)` | `T*` | The same as `memcopy`, under C's name |

### `std::memory::ArenaPtr<T>` (class)

A pointer to one object in an `Arena`. Using it after the arena is reset throws an `arena_error` instead of reading freed memory.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ArenaPtr(...)` | `()` | — | A pointer to nothing |
| `create` (static) | `(detail::ArenaHandle&: arena)`<br>`(detail::ArenaHandle&: arena, const T&: value)` | `ArenaPtr<T>` | Makes an object in an arena's handle; `Arena::make` is the usual way |
| `belongs` (static) | `(const detail::ArenaHandle&: arena, const ArenaPtr<T>&: p)` | `bool` | Whether `p` was made in `arena` |
| `valid` | `()` | `bool` | Whether it points to a live object |
| `expired` | `()` | `bool` | Whether its arena was reset since it was made |
| `reset` | `()` | `void` | Lets go of the object |
| `get` | `()` | `T*` | The raw pointer |
| `generation` | `()` | `unsigned long int` | Which reset of the arena it belongs to |
| `use_count` | `()` | `unsigned long int` | How many pointers and arrays (plus the arena) share the arena's memory |
| `same_arena` | `(const ArenaPtr<T>&: other)` | `bool` | Whether two pointers come from the same arena |
| `same` | `(const ArenaPtr<T>&: other)` | `bool` | Whether two pointers point to the same object |
| `value` | `()` | `T&` | The object. Throws an `arena_error` if expired |
| `operator*` | `()` | `T&` | The object |
| `operator->` | `()` | `T*` | Reaches the object's members |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator==` | `(const ArenaPtr<T>&: other)` | `bool` | True when the two are equal |

### `std::memory::ArenaArray<T>` (class)

A fixed-size array in an `Arena`, with checked indexes.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `ArenaArray(...)` | `()` | — | An empty array |
| `create` (static) | `(detail::ArenaHandle&: arena, unsigned long int: count)`<br>`(detail::ArenaHandle&: arena, unsigned long int: count, const T&: fill)`<br>`(detail::ArenaHandle&: arena, const std::collections::Vector<T>&: values)` | `ArenaArray<T>` | Makes an array in an arena's handle; `Arena::make_array` is the usual way |
| `valid` | `()` | `bool` | Whether it owns an array |
| `expired` | `()` | `bool` | Whether its arena was reset since it was made |
| `reset` | `()` | `void` | Lets go of the array |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | True when there are none |
| `to_vector` | `()` | `std::collections::Vector<T>` | A copy of the elements as a `Vector` |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator[]` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`; out of range throws a `arena_error` |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `element` | `(unsigned long int: index)` | `ArenaPtr<T>` | An `ArenaPtr` to element `index` |
| `data` | `()` | `T*` | The raw pointer to the first element |
| `begin` | `()` | `T*` | A pointer to the first element, for `for` loops |
| `end` | `()` | `T*` | A pointer just past the last element |

### `std::memory::Arena` (class)

A fast allocator for many objects that are thrown away together. Copies of an `Arena` are the same arena.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Arena(...)` | `()`<br>`(unsigned long int: block_size)`<br>`(unsigned long int: block_size, unsigned long int: max_block_size, bool: thread_safe)` | — | An arena taking memory in blocks, 64 KB at first and doubling up to 16 MB, or `block_size` at first |
| `make<T>` | `()`<br>`(const T&: value)` | `ArenaPtr<T>` | Makes an object in the arena, empty or a copy of `value` |
| `make_array<T>` | `(unsigned long int: count)`<br>`(unsigned long int: count, const T&: fill)`<br>`(const std::collections::Vector<T>&: values)` | `ArenaArray<T>` | Makes an array in the arena, of `count` default elements, copies of `fill`, or a copy of a vector |
| `owns<T>` | `(const ArenaPtr<T>&: p)` | `bool` | Whether a pointer was made by this arena |
| `reset` | `()` | `void` | Destroys everything in the arena and frees it for reuse. Every older pointer and array becomes expired |
| `clear` | `()` | `void` | The same as `reset()` |
| `shrink_to_fit` | `()` | `void` | Gives back blocks the arena isn't using |
| `reserve` | `(unsigned long int: bytes)` | `void` | Makes sure that many bytes are ready, so the next allocations don't need new blocks |
| `bytes_used` | `()` | `unsigned long int` | Bytes in use |
| `bytes_reserved` | `()` | `unsigned long int` | Bytes held from the system |
| `object_count` | `()` | `unsigned long int` | How many objects are alive in it |
| `handle_count` | `()` | `unsigned long int` | How many `ArenaPtr`s and `ArenaArray`s still refer to it |
| `block_count` | `()` | `unsigned long int` | How many blocks it holds |
| `generation` | `()` | `unsigned long int` | How many times it has been reset, plus 1 |
| `block_size` | `()` | `unsigned long int` | The size of the next block |
| `max_block_size` | `()` | `unsigned long int` | The largest a block grows to |
| `thread_safe` | `()` | `bool` | Whether several threads can use it at once |
| `operator==` | `(const Arena&: other)` | `bool` | True when the two are equal |

### `std::memory::UniquePtr<T>` (class)

Owns one object made with `new` and deletes it when it goes away. It can be moved, not copied.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `UniquePtr(...)` | `()`<br>`(T*: p)`<br>`(UniquePtr&&: other)` | — | No object, or ownership of `p` |
| `operator=` | `(UniquePtr&&: other)` | `UniquePtr&` | Takes over another `UniquePtr`, deleting what it owned |
| `operator UniquePtr<U>` | `()` | `UniquePtr<U>` | Moves ownership into a `UniquePtr` of a base class |
| `get` | `()` | `T*` | The raw pointer, still owned |
| `release` | `()` | `owned T*` | Gives up ownership and returns the pointer, which the caller must delete |
| `reset` | `()`<br>`(T*: p)` | `void` | Deletes the object, then owns `p` if given |
| `swap` | `(UniquePtr&: other)` | `void` | Exchanges with another |
| `valid` | `()` | `bool` | Whether it owns an object |
| `empty` | `()` | `bool` | Whether it owns nothing |
| `value` | `()` | `T&` | The object. Throws a `pointer_error` when empty |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator*` | `()` | `T&` | The object |
| `operator->` | `()` | `T*` | Reaches the object's members |
| `operator==` | `(const UniquePtr&: other)` | `bool` | True when the two are equal |

### `std::memory::UniqueArray<T>` (class)

Owns an array made with `new T[n]`, remembers its size, checks every index and frees it with `delete[]`. It can be moved, not copied.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `UniqueArray(...)` | `()`<br>`(T*: p, unsigned long int: n)`<br>`(UniqueArray&&: other)` | — | No array, or ownership of `n` elements at `p` |
| `operator=` | `(UniqueArray&&: other)` | `UniqueArray&` | Takes over another `UniqueArray`, freeing what it owned |
| `release` | `()` | `owned[] T*` | Gives up ownership and returns the pointer, which the caller must free with `delete[]` |
| `reset` | `()`<br>`(T*: p, unsigned long int: n)` | `void` | Frees the array, then owns `n` elements at `p` if given |
| `swap` | `(UniqueArray&: other)` | `void` | Exchanges with another |
| `get` | `()` | `T*` | The raw pointer to the first element |
| `data` | `()` | `T*` | The raw pointer to the first element |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | True when there are none |
| `valid` | `()` | `bool` | Whether it owns an array |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`; out of range throws a `pointer_error` |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `begin` | `()` | `T*` | A pointer to the first element, for `for` loops |
| `end` | `()` | `T*` | A pointer just past the last element |
| `to_vector` | `()` | `std::collections::Vector<T>` | A copy of the elements as a `Vector` |
| `operator[]` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator==` | `(const UniqueArray&: other)` | `bool` | True when the two are equal |

### `std::memory::WeakPtr<T>` (class)

Watches an object a `SharedPtr` owns without keeping it alive.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `WeakPtr(...)` | `()`<br>`(const SharedPtr<T>&: owner)`<br>`(const WeakPtr&: other)`<br>`(WeakPtr&&: other)` | — | Watches nothing, or the object a `SharedPtr` owns |
| `operator=` | `(const WeakPtr&: other)`<br>`(WeakPtr&&: other)` | `WeakPtr&` | Watches what another `WeakPtr` watches |
| `operator WeakPtr<U>` | `()` | `WeakPtr<U>` | Converts to a `WeakPtr` of a base class |
| `lock` | `()` | `SharedPtr<T>` | A `SharedPtr` to the object, or an empty one if it's gone |
| `expired` | `()` | `bool` | Whether the object is gone |
| `use_count` | `()` | `unsigned long int` | How many `SharedPtr`s own the object |
| `reset` | `()` | `void` | Stops watching |
| `swap` | `(WeakPtr&: other)` | `void` | Exchanges with another |

### `std::memory::SharedPtr<T>` (class)

Shares ownership of one object; it's deleted when the last owner goes away.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `SharedPtr(...)` | `()`<br>`(T*: p)`<br>`(UniquePtr<T>&&: owner)`<br>`(const SharedPtr&: other)`<br>`(SharedPtr&&: other)`<br>`(const SharedPtr<U>&: owner, T*: p)` | — | No object, ownership of `p`, or ownership taken from a `UniquePtr` |
| `operator=` | `(const SharedPtr&: other)`<br>`(SharedPtr&&: other)` | `SharedPtr&` | Shares another's object, letting go of its own |
| `operator SharedPtr<U>` | `()` | `SharedPtr<U>` | Converts to a `SharedPtr` of a base class, sharing ownership |
| `operator WeakPtr<T>` | `()` | `WeakPtr<T>` | A `WeakPtr` watching the object |
| `get` | `()` | `T*` | The raw pointer |
| `reset` | `()`<br>`(T*: p)` | `void` | Lets go of the object (deleting it if this was the last owner), then owns `p` if given |
| `swap` | `(SharedPtr&: other)` | `void` | Exchanges with another |
| `use_count` | `()` | `unsigned long int` | How many `SharedPtr`s own the object |
| `unique` | `()` | `bool` | Whether this is the only owner |
| `valid` | `()` | `bool` | Whether it owns an object |
| `empty` | `()` | `bool` | Whether it owns nothing |
| `owner_before<U>` | `(const SharedPtr<U>&: other)` | `bool` | An ordering by owner, for sorting pointers |
| `same_owner<U>` | `(const SharedPtr<U>&: other)` | `bool` | Whether two pointers share ownership of the same object |
| `value` | `()` | `T&` | The object. Throws a `pointer_error` when empty |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator*` | `()` | `T&` | The object |
| `operator->` | `()` | `T*` | Reaches the object's members |
| `operator==` | `(const SharedPtr&: other)` | `bool` | True when the two are equal |

### `std::memory::SharedArray<T>` (class)

Shares ownership of an array; it's freed when the last copy goes away.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `SharedArray(...)` | `()`<br>`(T*: p, unsigned long int: n)`<br>`(UniqueArray<T>&&: owner)`<br>`(const SharedArray&: other)`<br>`(SharedArray&&: other)` | — | No array, ownership of `n` elements at `p`, or ownership taken from a `UniqueArray` |
| `operator=` | `(const SharedArray&: other)`<br>`(SharedArray&&: other)` | `SharedArray&` | Shares another's array |
| `reset` | `()`<br>`(T*: p, unsigned long int: n)` | `void` | Lets go of the array, then owns `n` elements at `p` if given |
| `swap` | `(SharedArray&: other)` | `void` | Exchanges with another |
| `use_count` | `()` | `unsigned long int` | How many copies share the array |
| `unique` | `()` | `bool` | Whether this is the only copy |
| `get` | `()` | `T*` | The raw pointer to the first element |
| `data` | `()` | `T*` | The raw pointer to the first element |
| `size` | `()` | `unsigned long int` | How many elements |
| `empty` | `()` | `bool` | True when there are none |
| `valid` | `()` | `bool` | Whether it owns an array |
| `at` | `(unsigned long int: index)` | `T&` | Element `index`; out of range throws a `pointer_error` |
| `front` | `()` | `T&` | The first element |
| `back` | `()` | `T&` | The last element |
| `begin` | `()` | `T*` | A pointer to the first element, for `for` loops |
| `end` | `()` | `T*` | A pointer just past the last element |
| `to_vector` | `()` | `std::collections::Vector<T>` | A copy of the elements as a `Vector` |
| `operator[]` | `(unsigned long int: index)` | `T&` | Element `index`, checked |
| `operator bool` | `()` | `bool` | The same as `valid()` |
| `operator==` | `(const SharedArray&: other)` | `bool` | True when the two are equal |

### `std::memory::EnableSharedFromThis<T>` (class)

A base class that lets an object owned by a `SharedPtr` get a `SharedPtr` to itself.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `shared_from_this` | `()` | `SharedPtr<T>` | A `SharedPtr` to this object, sharing its ownership |
| `weak_from_this` | `()` | `WeakPtr<T>` | A `WeakPtr` to this object |

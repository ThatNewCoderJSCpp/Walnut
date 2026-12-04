# Library reference generator

`library_reference.py` writes the **Reference** section at the end of each page in `Documentation/Library`. It reads every public name, signature, overload, field and constant from `Library/<module>.walh` (with `library_api.py`) and takes the "What it does" text from `descriptions/<module>.tsv`.

```
python3 Tools/docs/library_reference.py              # every module
python3 Tools/docs/library_reference.py time crypto  # just these
SHOW_MISSING=1 python3 Tools/docs/library_reference.py collections
```

Everything from the line `## Reference` to the end of a page is replaced each time, so the hand-written part above it is never touched. The script prints how many names have no description; `SHOW_MISSING=1` lists them.

## Description files

Each line is a name, a tab, and its description. A line starting with `## ` sets the scope the following names belong to:

```
## std::time::Duration
total_seconds	Whole seconds, cut toward zero
## std::time
Duration	A signed count of nanoseconds
```

- A type's own description goes under its enclosing scope, as `Duration` does above.
- Overloads share one description.
- `constructor` is the key for constructors, and operators are written as `operator+`, `operator[]`, `operator bool` and so on.
- `*` stands for a group of six or more sibling types with the same members, which the page shows as one table.
- Comparison and compound-assignment operators, and the members of `std::errors` classes, have built-in descriptions unless a file gives one.
- Unit constants in `units` are described from their scale, so they need no lines of their own.

Names in hidden namespaces (`detail`, `hidden namespace ...`), `hidden` declarations and private members are left out.

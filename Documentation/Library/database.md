# database

`database` is an embedded database: typed tables, hash and ordered indexes, a query planner, transactions, a write-ahead log on disk, and graph searches over edge tables. It is built on Fizmo's database library.

```walnut
import module.database
```

Everything is in the namespace `std::database`. Errors (a missing table, a wrong type, a `NOT NULL` or `UNIQUE` violation) are thrown as runtime errors, which `catch (...)` catches.

## A first example

```walnut
import module.io
import module.collections
import module.database

using std::database::Value;
using std::database::Record;
using std::database::Query;
using std::database::Schema;

function main() -> int {
    std::database::Database: db;
    Schema: s;
    s.add_integer("id").primary_key().auto_increment();
    s.add_text("title").not_null();
    s.add_float("rating");
    db.create_table("recipes", s);
    db.create_index("recipes", std::collections::Vector<string>{"rating"});

    Record: r;
    r.set("title", Value("Soup")).set("rating", Value(4.5));
    db.insert("recipes", r);

    auto: best = db.run(Query("recipes").where(std::database::column("rating").gt(Value(4.0))).order_by("rating", true));
    std::io::println(best.get(0, "title").as_text(), " ", best.plan());
    return 0;
} end function main
```

This prints `Soup INDEX RANGE ix_recipes_rating | ...`.

## Values

`Value` holds NULL, a `bool`, a `long int`, a `short float`, a `string` or a blob. Make one with `Value(5)`, `Value(4.5)`, `Value("text")`, `Value(true)`, `Value::null()` or `Value::from_blob(bytes)`, and read it with `as_int()`, `as_float()`, `as_text()`, `as_bool()`, `as_blob()`, or `int_or(fallback)` and the other `_or` methods. `is_null()`, `type()`, `to_string()` and `to_json()` work on any value. Integers and floats compare by value, so `Value(3) == Value(3.0)`.

## Tables

A `Schema` lists the columns, and each option applies to the column added last:

| Method | Does |
|---|---|
| `add_integer(name)`, `add_float(name)`, `add_text(name)`, `add_blob(name)`, `add_bool(name)` | adds a column |
| `primary_key()` | makes it the primary key (not null, unique, with a hash index) |
| `auto_increment()` | an integer that counts up when it's left out |
| `not_null()`, `nullable()` | whether NULL is allowed |
| `unique()` | no two rows may share a value (NULLs don't count) |
| `default_value(v)` | used when the column is left out |

`Database` has `create_table(name, schema)`, `drop_table`, `has_table`, `tables()`, `create_index(table, columns, kind, unique)` and `drop_index`. `kind` is `"ordered"` (the default; for ranges, `LIKE 'ab%'`, sorting and `min`/`max`) or `"hash"` (for `=` and `is_in`).

A `Record` is a row to insert or a set of changes: `set(column, value)`, `set_null(column)`, `get`, `has`, `columns()`.

| Method | Does |
|---|---|
| `insert(table, record)` | adds a row and returns its row ID |
| `insert_many(table, records)` | adds them all in one transaction |
| `update(table, where, changes)` | changes every matching row; returns how many |
| `remove(table, where)` | deletes every matching row; returns how many |
| `get(table, key)` | the row with that primary key, as a `Result` |
| `find(table, where)`, `all(table)` | matching rows |
| `count(table)`, `count_where(table, where)` | how many rows |

## Conditions

`std::database::column("name")` starts a condition; `std::database::param(i)` is the `i`th value passed to `run_with` or a prepared statement.

| Method | Means |
|---|---|
| `eq(v)`, `ne(v)`, `lt(v)`, `le(v)`, `gt(v)`, `ge(v)` | `=`, `!=`, `<`, `<=`, `>`, `>=` against a value |
| `eq_expr(e)` and the other `_expr` forms | the same against another expression, such as `param(0)` |
| `between(low, high)` | `low <= x <= high` |
| `is_in(values)`, `not_in(values)` | one of a `Vector<Value>` |
| `is_null()`, `is_not_null()` | |
| `like(pattern)`, `ilike(pattern)`, `starts_with(prefix)` | `%` is any run of characters, `_` any one; `ilike` ignores case |
| `both(e)`, `either(e)`, `negate()` | AND, OR, NOT (also `std::database::all_of(a, b)` and `any_of(a, b)`) |
| `plus`, `minus`, `times`, `divided_by`, `modulo`, `lower`, `upper`, `length`, `absolute`, `coalesce(v)` | values worked out from columns |

Comparisons with NULL are unknown, as in SQL, so `column("x").eq(Value::null())` matches nothing; use `is_null()`. Values are always passed separately from the condition, never pasted into text, so there is nothing to inject.

## Queries

`Query("table")` builds a query; every method returns the query, so they chain:

| Method | Does |
|---|---|
| `where(condition)` | keeps matching rows (calling it again ANDs the conditions) |
| `select(columns)`, `select_column(name)`, `select_as(expr, name)` | which columns come back; all of them by default |
| `join(table, left_column, right_column)`, `left_join(...)`, `join_as(table, alias, ...)` | joins another table; name columns `"table.column"` when both tables have them |
| `count(name)`, `count_column(column, name)`, `count_distinct`, `sum`, `avg`, `min`, `max` | aggregates, named `name` in the result |
| `group_by(column)`, `having(condition)` | groups, and conditions on the aggregates by their names |
| `order_by(column, descending)`, `order_by_expr(expr, descending)` | sorting; NULLs come first |
| `limit(n)`, `offset(n)`, `distinct()` | |
| `no_cache()` | skips the result cache for this query |

`db.run(query)` returns a `Result`: `size()`, `columns()`, `get(row, column)`, `at(row, index)`, `row(i)` and `column(name)` (as `Vector<Value>`), `scalar()` (the first value), `to_json()`, `to_text()`, and how it ran: `plan()`, `used_index()`, `cache_hit()`, `rows_examined()`, `elapsed_us()`. `db.explain(query)` gives the plan without the rows, and `db.prepare(query)` gives a `Statement` to `run(params)` many times.

## Speed

The engine stores each column as a typed array, filters 64 rows at a time with bitmasks, and skips blocks of 1,024 rows whose minimum and maximum can't match. Hash indexes answer `=` and `is_in` directly; ordered indexes (B-trees) answer ranges, prefixes, `order_by` with `limit` (it stops after `limit` rows), and `count` and `min`/`max` without reading rows. The planner counts how many rows each index would give before choosing one, can merge two indexes for an `either`, and joins through an index or a hash table. A repeated query comes from a cache until one of its tables changes. With 200,000 rows, a hash lookup took 8 µs against 270 µs for a scan, and `order_by("price").limit(10)` took 6 µs from an index against 3.8 ms without one.

## Transactions

```walnut
bool: done = db.run_transaction([](std::database::Transaction: tx) -> bool {
    std::database::Record: change;
    change.set("balance", std::database::Value(40));
    tx.update("accounts", std::database::column("id").eq(std::database::Value(1)), change);
    return true;
});
```

Returning `true` commits, `false` rolls back, and a thrown error rolls back and keeps going up. `db.begin()` gives a `Transaction` to `commit()` or `rollback()` by hand. A transaction has `insert`, `update`, `remove`, `clear`, `create_table`, `create_index`, `drop_table` and `run`, and sees its own changes. One writer runs at a time; readers run together.

## Files

`Database::open("data/app")` keeps the database in two files: `data/app.fzdb`, a checksummed snapshot, and `data/app.wal`, a log of committed transactions. Opening replays the log, and a crash loses at most the transaction being written. `checkpoint()` writes a new snapshot and empties the log (it also happens on its own when the log grows past 64 MB). `Database::open_durable(path)` waits for the disk on every commit. `Database()` alone keeps everything in memory.

## Graphs

`db.graph_of(table, from_column, to_column, weight_column, directed)` reads an edge table as a graph, and is rebuilt only after the table changes:

| Method | Does |
|---|---|
| `bfs(start, max_depth)`, `bfs_depths(start, max_depth)` | nodes in breadth-first order, and how far each is |
| `dfs(start, max_depth)` | nodes in depth-first order |
| `shortest_path(source, target)`, `path_cost(source, target)` | fewest steps, or the lowest total weight when there is a weight column |
| `reachable(source, target)` | |
| `neighbors(node)`, `incoming(node)` | |
| `component_count()`, `component(i)` | connected groups, largest first |
| `topological_order()`, `has_cycle()` | an order where every edge points forward (empty when there is a cycle) |

Other things: `maintain()` tidies internal statistics after many changes, `set_cache(entries, rows)` sizes the result cache (`set_cache(0, 0)` turns it off), and `stats_json()` reports rows, memory, cache hits and commits.

## Reference

Every public name in `database`, with its parameters and what it gives back. Overloads share a row, one line per overload. The sections above explain how the pieces fit together.

### `std::database`

| Name | Parameters | Returns | What it does |
|---|---|---|---|
| `column` | `(const string&: name)` | `Expr` | Starts a condition on a column |
| `param` | `(unsigned long int: index)` | `Expr` | The `index`th value passed to `run_with` or a prepared statement |
| `literal` | `(const Value&: v)` | `Expr` | A fixed value in an expression |
| `all_of` | `(const Expr&: a, const Expr&: b)` | `Expr` | Both conditions (SQL `AND`) |
| `any_of` | `(const Expr&: a, const Expr&: b)` | `Expr` | Either condition (SQL `OR`) |
| `like_match` | `(const string&: subject, const string&: pattern)` | `bool` | Whether `subject` matches a `LIKE` pattern, where `%` is any run and `_` any one character |

### `std::database::Value` (class)

One database value: NULL, a `bool`, a `long int`, a `short float`, a `string` or a blob.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Value(...)` | `()`<br>`(unsigned int: v)`<br>`(unsigned long int: v)`<br>`(short float: v)`<br>`(float: v)`<br>`(const string&: v)`<br>`(bool: v)` | — | NULL, or a value of whichever type is given |
| `null` (static) | `()` | `Value` | NULL |
| `from_int` (static) | `(unsigned long int: v)` | `Value` | An integer value |
| `from_float` (static) | `(short float: v)` | `Value` | A float value |
| `from_text` (static) | `(const string&: v)` | `Value` | A text value |
| `from_bool` (static) | `(bool: v)` | `Value` | A `bool` value |
| `from_blob` (static) | `(const string&: bytes)` | `Value` | A blob of raw bytes |
| `type` | `()` | `string` | The name of the type it holds |
| `is_null` | `()` | `bool` | Whether it's NULL |
| `is_int` | `()` | `bool` | Whether it's an integer |
| `is_float` | `()` | `bool` | Whether it's a float |
| `is_number` | `()` | `bool` | Whether it's an integer or a float |
| `is_text` | `()` | `bool` | Whether it's text |
| `is_bool` | `()` | `bool` | Whether it's a `bool` |
| `is_blob` | `()` | `bool` | Whether it's a blob |
| `as_int` | `()` | `long int` | The value as an integer |
| `as_float` | `()` | `short float` | The value as a float |
| `as_bool` | `()` | `bool` | The value as a `bool` |
| `as_text` | `()` | `string` | The value as text |
| `as_blob` | `()` | `string` | The value's bytes |
| `int_or` | `(long int: fallback)` | `long int` | The integer, or `fallback` when it isn't one |
| `float_or` | `(short float: fallback)` | `short float` | The float, or `fallback` when it isn't a number |
| `text_or` | `(const string&: fallback)` | `string` | The text, or `fallback` when it isn't text |
| `to_string` | `()` | `string` | The value as text, `NULL` for NULL |
| `to_json` | `()` | `string` | The value as JSON |
| `compare` | `(const Value&: other)` | `long int` | Negative, zero or positive as this sorts before, with or after `other` |
| `operator==` | `(const Value&: other)` | `bool` | True when the two are equal |
| `operator!=` | `(const Value&: other)` | `bool` | True when the two differ |
| `operator<` | `(const Value&: other)` | `bool` | True when this one comes before the other |

### `std::database::Expr` (class)

A condition or calculation over columns, built with methods. Values are always kept apart from the expression, so there is nothing to inject.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Expr(...)` | `()` | — | An empty expression |
| `column` (static) | `(const string&: name)` | `Expr` | A column |
| `literal` (static) | `(const Value&: v)` | `Expr` | A fixed value |
| `param` (static) | `(unsigned long int: index)` | `Expr` | Parameter `index` |
| `eq` | `(const Value&: v)` | `Expr` | Equal to `v` |
| `ne` | `(const Value&: v)` | `Expr` | Not equal to `v` |
| `lt` | `(const Value&: v)` | `Expr` | Less than `v` |
| `le` | `(const Value&: v)` | `Expr` | Less than or equal to `v` |
| `gt` | `(const Value&: v)` | `Expr` | Greater than `v` |
| `ge` | `(const Value&: v)` | `Expr` | Greater than or equal to `v` |
| `eq_expr` | `(const Expr&: other)` | `Expr` | Equal to another expression, such as `param(0)` |
| `ne_expr` | `(const Expr&: other)` | `Expr` | Not equal to another expression |
| `lt_expr` | `(const Expr&: other)` | `Expr` | Less than another expression |
| `le_expr` | `(const Expr&: other)` | `Expr` | Less than or equal to another expression |
| `gt_expr` | `(const Expr&: other)` | `Expr` | Greater than another expression |
| `ge_expr` | `(const Expr&: other)` | `Expr` | Greater than or equal to another expression |
| `between` | `(const Value&: low, const Value&: high)` | `Expr` | From `low` to `high`, both included |
| `is_in` | `(const std::collections::Vector<Value>&: values)` | `Expr` | Equal to one of `values` |
| `not_in` | `(const std::collections::Vector<Value>&: values)` | `Expr` | Equal to none of `values` |
| `is_null` | `()` | `Expr` | Is NULL (comparing with NULL never matches, as in SQL) |
| `is_not_null` | `()` | `Expr` | Isn't NULL |
| `like` | `(const string&: pattern)` | `Expr` | Matches a pattern where `%` is any run and `_` any one character |
| `ilike` | `(const string&: pattern)` | `Expr` | `like`, ignoring case |
| `starts_with` | `(const string&: prefix)` | `Expr` | Begins with `prefix` |
| `both` | `(const Expr&: other)` | `Expr` | This and `other` (SQL `AND`) |
| `either` | `(const Expr&: other)` | `Expr` | This or `other` (SQL `OR`) |
| `negate` | `()` | `Expr` | Not this |
| `plus` | `(const Expr&: other)` | `Expr` | This plus `other` |
| `minus` | `(const Expr&: other)` | `Expr` | This minus `other` |
| `times` | `(const Expr&: other)` | `Expr` | This times `other` |
| `divided_by` | `(const Expr&: other)` | `Expr` | This divided by `other` |
| `modulo` | `(const Expr&: other)` | `Expr` | The remainder of this divided by `other` |
| `lower` | `()` | `Expr` | The text in lower case |
| `upper` | `()` | `Expr` | The text in upper case |
| `length` | `()` | `Expr` | The text's length |
| `absolute` | `()` | `Expr` | The absolute value |
| `coalesce` | `(const Value&: fallback)` | `Expr` | This, or `fallback` when it's NULL |
| `empty` | `()` | `bool` | Whether the expression is empty |
| `to_string` | `()` | `string` | The expression as SQL-like text |

### `std::database::Record` (class)

A row to insert, or a set of changes to make.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Record(...)` | `()` | — | An empty record |
| `set` | `(const string&: column, const Value&: v)` | `Record&` | Sets a column's value, giving the record back so calls chain |
| `set_null` | `(const string&: column)` | `Record&` | Sets a column to NULL |
| `has` | `(const string&: column)` | `bool` | Whether a column is set |
| `get` | `(const string&: column)` | `Value` | A column's value |
| `size` | `()` | `unsigned long int` | How many columns are set |
| `columns` | `()` | `std::collections::Vector<string>` | The names of the columns set |
| `clear` | `()` | `void` | Unsets every column |

### `std::database::Schema` (class)

A table's columns, built one at a time; each modifier applies to the last column added.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Schema(...)` | `()` | — | No columns |
| `add_integer` | `(const string&: name)` | `Schema&` | Adds an integer column |
| `add_float` | `(const string&: name)` | `Schema&` | Adds a float column |
| `add_text` | `(const string&: name)` | `Schema&` | Adds a text column |
| `add_blob` | `(const string&: name)` | `Schema&` | Adds a blob column |
| `add_bool` | `(const string&: name)` | `Schema&` | Adds a `bool` column |
| `primary_key` | `()` | `Schema&` | Makes the last column the primary key: not null, unique, with a hash index |
| `auto_increment` | `()` | `Schema&` | Fills the last column with the next number when a row leaves it out |
| `not_null` | `()` | `Schema&` | Forbids NULL in the last column |
| `unique` | `()` | `Schema&` | Forbids two rows sharing a value in the last column (NULLs don't count) |
| `nullable` | `()` | `Schema&` | Allows NULL in the last column |
| `default_value` | `(const Value&: v)` | `Schema&` | The value the last column gets when a row leaves it out |
| `size` | `()` | `unsigned long int` | How many columns |
| `column_names` | `()` | `std::collections::Vector<string>` | The column names |

### `std::database::Query` (class)

A query on a table, built with methods: conditions, joins, columns, grouping, sorting and limits.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Query(...)` | `()`<br>`(const string&: table)` | — | An empty query, or one on `table` |
| `alias` | `(const string&: name)` | `Query&` | A short name for the table, for joins |
| `where` | `(const Expr&: condition)` | `Query&` | Keeps only rows that meet `condition` |
| `join` | `(const string&: table, const string&: left_column, const string&: right_column)` | `Query&` | Joins another table where `left_column` equals `right_column` |
| `join_as` | `(const string&: table, const string&: alias, const string&: left_column, const string&: right_column)` | `Query&` | Joins another table under an alias |
| `left_join` | `(const string&: table, const string&: left_column, const string&: right_column)` | `Query&` | Joins another table, keeping rows with no match (their columns are NULL) |
| `select` | `(const std::collections::Vector<string>&: columns)` | `Query&` | Which columns to give back |
| `select_column` | `(const string&: column)` | `Query&` | Adds one column to give back |
| `select_as` | `(const Expr&: expression, const string&: name)` | `Query&` | Gives back an expression under a name |
| `count` | `(const string&: name = "count")` | `Query&` | Counts rows into a column called `name` |
| `count_column` | `(const string&: column, const string&: name)` | `Query&` | Counts non-NULL values of a column |
| `count_distinct` | `(const string&: column, const string&: name)` | `Query&` | Counts different values of a column |
| `sum` | `(const string&: column, const string&: name)` | `Query&` | Adds up a column |
| `avg` | `(const string&: column, const string&: name)` | `Query&` | Averages a column |
| `min` | `(const string&: column, const string&: name)` | `Query&` | The smallest value of a column |
| `max` | `(const string&: column, const string&: name)` | `Query&` | The largest value of a column |
| `group_by` | `(const string&: column)` | `Query&` | Groups rows by a column, for the counts and sums |
| `having` | `(const Expr&: condition)` | `Query&` | Keeps only groups that meet `condition` |
| `order_by` | `(const string&: column, bool: descending = false)` | `Query&` | Sorts by a column; NULLs come first |
| `order_by_expr` | `(const Expr&: expression, bool: descending = false)` | `Query&` | Sorts by an expression |
| `limit` | `(unsigned long int: count)` | `Query&` | Gives back at most `count` rows |
| `offset` | `(unsigned long int: count)` | `Query&` | Skips the first `count` rows |
| `distinct` | `()` | `Query&` | Drops repeated rows |
| `no_cache` | `()` | `Query&` | Skips the result cache for this query |
| `table` | `()` | `string` | The table's name |

### `std::database::Result` (class)

The rows a query gave, and how it ran.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Result(...)` | `()` | — | No rows |
| `size` | `()` | `unsigned long int` | How many rows |
| `empty` | `()` | `bool` | Whether there are no rows |
| `column_count` | `()` | `unsigned long int` | How many columns |
| `columns` | `()` | `std::collections::Vector<string>` | The column names |
| `get` | `(unsigned long int: row, const string&: column)` | `Value` | The value at a row and column name |
| `at` | `(unsigned long int: row, unsigned long int: column)` | `Value` | The value at a row and column index |
| `scalar` | `()` | `Value` | The first value, for a query that gives one |
| `to_json` | `()` | `string` | The rows as JSON |
| `to_text` | `()` | `string` | The rows as a text table |
| `plan` | `()` | `string` | How the query ran, such as `INDEX RANGE ix_recipes_rating` |
| `used_index` | `()` | `bool` | Whether an index was used |
| `cache_hit` | `()` | `bool` | Whether the result came from the cache |
| `rows_examined` | `()` | `unsigned long int` | How many rows were looked at |
| `elapsed_us` | `()` | `unsigned long int` | How long it took, in microseconds |
| `row` | `(unsigned long int: index)` | `std::collections::Vector<Value>` | Row `index`'s values |
| `column` | `(const string&: name)` | `std::collections::Vector<Value>` | A column's values, every row |

### `std::database::Graph` (class)

An edge table read as a graph, for searches and shortest paths.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Graph(...)` | `()` | — | An empty graph |
| `node_count` | `()` | `unsigned long int` | How many nodes |
| `edge_count` | `()` | `unsigned long int` | How many edges |
| `contains` | `(const Value&: node)` | `bool` | Whether `node` is in the graph |
| `path_cost` | `(const Value&: source, const Value&: target)` | `short float` | The lowest total weight from `source` to `target` |
| `reachable` | `(const Value&: source, const Value&: target)` | `bool` | Whether there's a path from `source` to `target` |
| `component_count` | `()` | `unsigned long int` | How many connected groups |
| `has_cycle` | `()` | `bool` | Whether there's a loop |
| `neighbors` | `(const Value&: node)` | `std::collections::Vector<Value>` | The nodes an edge from `node` leads to |
| `incoming` | `(const Value&: node)` | `std::collections::Vector<Value>` | The nodes with an edge to `node` |
| `bfs` | `(const Value&: start, unsigned long int: max_depth = 9223372036854775807)` | `std::collections::Vector<Value>` | Nodes in breadth-first order from `start`, at most `max_depth` steps away |
| `dfs` | `(const Value&: start, unsigned long int: max_depth = 9223372036854775807)` | `std::collections::Vector<Value>` | Nodes in depth-first order from `start` |
| `bfs_depths` | `(const Value&: start, unsigned long int: max_depth = 9223372036854775807)` | `std::collections::Vector<unsigned long int>` | How many steps each node in `bfs` order is from `start` |
| `shortest_path` | `(const Value&: source, const Value&: target)` | `std::collections::Vector<Value>` | The nodes on the path with the fewest steps, or the lowest weight when there's a weight column |
| `component` | `(unsigned long int: index)` | `std::collections::Vector<Value>` | Connected group `index`, largest first |
| `topological_order` | `()` | `std::collections::Vector<Value>` | The nodes with every edge pointing forward |

### `std::database::Transaction` (class)

Changes that are all kept or all undone. It sees its own changes.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Transaction(...)` | `()` | — | No transaction |
| `create_table` | `(const string&: name, const Schema&: schema)` | `void` | Creates a table |
| `drop_table` | `(const string&: name)` | `bool` | Drops a table; gives whether it existed |
| `create_index` | `(const string&: table, const std::collections::Vector<string>&: columns, const string&: kind = "ordered", bool: unique = false)` | `void` | Creates an index, `"ordered"` or `"hash"` |
| `insert` | `(const string&: table, const Record&: row)` | `unsigned long int` | Adds a row and gives its row ID |
| `update` | `(const string&: table, const Expr&: where, const Record&: changes)` | `unsigned long int` | Changes the rows that meet `where` and gives how many |
| `remove` | `(const string&: table, const Expr&: where)` | `unsigned long int` | Removes the rows that meet `where` and gives how many |
| `clear` | `(const string&: table)` | `unsigned long int` | Removes every row and gives how many |
| `run` | `(const Query&: q)` | `Result` | Runs a query, seeing this transaction's changes |
| `run_with` | `(const Query&: q, const std::collections::Vector<Value>&: params)` | `Result` | Runs a query with parameters |
| `commit` | `()` | `void` | Keeps every change |
| `rollback` | `()` | `void` | Undoes every change |
| `active` | `()` | `bool` | Whether it hasn't been committed or rolled back |

### `std::database::Statement` (class)

A prepared query, planned once and run many times with different parameters.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Statement(...)` | `()` | — | No statement |
| `run` | `(const std::collections::Vector<Value>&: params)` | `Result` | Runs it with these parameters |

### `std::database::Database` (class)

An embedded database: typed tables, hash and ordered indexes, a query planner, transactions and a write-ahead log on disk.

| Member | Parameters | Returns | What it does |
|---|---|---|---|
| `Database(...)` | `()` | — | A database kept only in memory |
| `open` (static) | `(const string&: path)` | `Database` | A database kept in `path.fzdb` (a snapshot) and `path.wal` (a log of commits), replaying the log |
| `open_durable` (static) | `(const string&: path)` | `Database` | The same, waiting for the disk on every commit |
| `create_table` | `(const string&: name, const Schema&: schema)` | `void` | Creates a table |
| `drop_table` | `(const string&: name)` | `bool` | Drops a table; gives whether it existed |
| `has_table` | `(const string&: name)` | `bool` | Whether a table exists |
| `tables` | `()` | `std::collections::Vector<string>` | Every table's name |
| `create_index` | `(const string&: table, const std::collections::Vector<string>&: columns, const string&: kind = "ordered", bool: unique = false)` | `void` | Creates an index on columns: `"ordered"` (ranges, prefixes, sorting) or `"hash"` (`=` and `is_in`), optionally unique |
| `drop_index` | `(const string&: table, const string&: name)` | `bool` | Drops an index; gives whether it existed |
| `insert` | `(const string&: table, const Record&: row)` | `unsigned long int` | Adds a row and gives its row ID |
| `insert_many` | `(const string&: table, const std::collections::Vector<Record>&: rows)` | `unsigned long int` | Adds rows in one transaction and gives how many |
| `update` | `(const string&: table, const Expr&: where, const Record&: changes)` | `unsigned long int` | Changes the rows that meet `where` and gives how many |
| `remove` | `(const string&: table, const Expr&: where)` | `unsigned long int` | Removes the rows that meet `where` and gives how many |
| `run` | `(const Query&: q)` | `Result` | Runs a query |
| `run_with` | `(const Query&: q, const std::collections::Vector<Value>&: params)` | `Result` | Runs a query with parameters for `param(i)` |
| `find` | `(const string&: table, const Expr&: where)` | `Result` | The rows of a table that meet `where` |
| `all` | `(const string&: table)` | `Result` | Every row of a table |
| `count` | `(const string&: table)` | `unsigned long int` | How many rows a table has |
| `count_where` | `(const string&: table, const Expr&: where)` | `unsigned long int` | How many rows meet `where` |
| `get` | `(const string&: table, const Value&: key)` | `Result` | The row with that primary key |
| `explain` | `(const Query&: q)` | `string` | How a query would run, without running it |
| `prepare` | `(const Query&: q)` | `Statement` | Plans a query once, for running many times |
| `begin` | `()` | `Transaction` | Starts a transaction to commit or roll back by hand |
| `run_transaction` | `(function(Transaction) -> bool: body)` | `bool` | Runs `body` in a transaction: `true` commits, `false` rolls back, and a thrown error rolls back and goes on up. Gives whether it committed |
| `graph_of` | `(const string&: table, const string&: from_column, const string&: to_column, const string&: weight_column = "", bool: directed = true)` | `Graph` | Reads an edge table as a graph, rebuilt only after the table changes |
| `checkpoint` | `()` | `void` | Writes a new snapshot and empties the log |
| `maintain` | `()` | `void` | Tidies internal statistics after many changes |
| `set_cache` | `(unsigned long int: entries, unsigned long int: rows)` | `void` | Sizes the result cache; `(0, 0)` turns it off |
| `clear_cache` | `()` | `void` | Empties the result cache |
| `row_count` | `()` | `unsigned long int` | How many rows every table holds together |
| `cache_hits` | `()` | `unsigned long int` | How many queries the cache answered |
| `cache_misses` | `()` | `unsigned long int` | How many queries ran |
| `stats_json` | `()` | `string` | Rows, memory, cache hits and commits, as JSON |

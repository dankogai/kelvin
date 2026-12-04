# Arrays: `[T]`, `[T](N)` and `.count`

A row of values of one type: fixed, `[T](N)`, or growing, `$[T]`.

## Synopsis

```swift
var a:[int32](4)                      // C: int32_t a[4]
let b = [1, 2, 3]                     // [i64](3), inferred
let m = [[1, 2], [3, 4]]              // [[i64](2)](2)
var z = [uint8](256)                  // uint8_t z[256] = {0}
for i in 0..<a.count { a[i] = a[i] * 2 }
var xs = $[1, 2, 3]                   // Array<i64>, on the heap
xs += 4                               // append; also xs.append(4)
println(b.count, " ", m[1][0], " ", z.size, " ", xs.count, " ", xs[3])   // 3 3 256 4 4
println(xs.join(", "), " ", $["a", "b"].joined())                   // 1, 2, 3, 4 ab
```

## Description

An array type is written in brackets, as Swift writes it, and its count
is a property. A fixed array lives where it is declared; one that grows
is `Array<T>`, on the heap, in [ownership.md](ownership.md).

This document has the types, the `[...]` initializers, `[T](n)` for a
zero-filled array, `.count` and `.size`, and what stays C's: an array
passed to a function is a pointer. Byte arrays that hold text are in
[cstr.md](cstr.md).

### The types

- `[T]` is an array of `T`, as Swift writes it, and `[T](N)` one of N
  elements (#49).
  - `[i32^](4)` is an array of four pointers, `[i32](4)^` a pointer to
    an array of four, and `[[i32](3)](2)` C's `int32_t m[2][3]`,
    indexed as `m[1][2]`.
  - A declaration with a value needs no count: `let a:[i32] = [1, 2, 3]`,
    or just `let a = [1, 2, 3]`, has three.
    - Its elements may be a struct's braces: `let ps:[point] = [{1, 2},
      {3, 4}]` has two (#875).
  - `[T](n)` is a value too, n zero-filled elements, with a count C
    computes at run time if need be (C's VLA, in a `var`).
  - A count never changes: `.count` is it, and `.size` the bytes,
    `count * sizeof(T)`.
  - A `var` array's elements may change, a `let` array's may not.
  - An array passed to a function is a pointer, as in C, so `.count`
    there is an error: pass the count beside it.

```swift
var a:[int32](4)                  // C: int32_t a[4]
var m:[[int32](3)](2)             // C: int32_t m[2][3], indexed m[1][2]
var ps:[int32^](4)                // C: int32_t *ps[4], four pointers
let q:[int32](4)^ := &a           // C: int32_t (*const q)[4]
let names:[cstr] = ["ab", "cd"] // the count, 2, comes from the value
struct bag { n: int64; xs: [int64](3) }
```

- `[[T]]` with a value counts every dimension: the outer from the rows,
  the inner from the first row, which every row must match, since C
  needs one inner count.
  - `var m:[[i64]] = [[1, 2, 3], [4, 5, 6]]` is `[[i64](3)](2)`; a row
    that is a string gives no count, so write it, `[[u8](3)]`.
- A qualifier is the elements', inside the brackets: `[const u8]`.
  - An element of a `[const T](N)` does not change, a `var`'s too, and
    behind a pointer, `r:[const i64](3)^`: `a[i] = v`, `r^[i] = v` and
    `r[k][i] = v` are errors, `this changes an element of a [const
    i64](3), whose elements are const` (#733).
- Suffixes still read left to right after the brackets: `[T](N)^` is a
  pointer to the array, `[T^](N)` an array of pointers.
  - A `[T](N)^` is given an array of its elements and its count
    (#798): `let r:[i64](2)^ := &v` of a `v:[f64](2)` is `'r' is a
    [i64](2)^, and this is [f64](2)^`, a `[f64](3)^` too, where C only
    warned.
  - A let's array is borrowed by a `[const T](N)^`, not by one that
    may change its elements.
  - A `[T](N)^` is an element, a value and a case too (#803):
    `Array<[i64](2)^>`, `${String: [i64](2)^}` and `[i64](2)^?`. In
    `$[...]` a `[` is an Array's in turn, so the Array's type is
    written `Array<[i64](2)^>`.
- `T[N]` and `T[]` are errors whose hint spells the type the new way.

### Initializers: `[...]`

An array is initialized with `[...]`, and a struct or union keeps
`{...}` (#48), nested too:

```swift
struct bag { n: int64; xs: [int64](3) }
struct point { x: int64; y: int64 }
let a:[int32](3) = [1, 2, 3]
let b = [1, 2, 3]                       // [i64](3), inferred
let m = [[1, 2], [3, 4]]                // [[i64](2)](2)
var g:bag = {1, [7, 8, 9]}              // an array inside a struct
let h:[point](2) = [{1, 2}, {3, 4}]     // structs inside an array
let sp:[int64](4) = [[2] = 9, [0] = 1]    // C's designators: [2] = 9
let s:[uint8] = "hi"                       // a string fills a byte array
```

- Where kelvinc sees the type, `{...}` for an array and `[...]` for a
  struct are errors with a hint. Where only C sees it (a C struct's
  member, a typedef), either is accepted, as both are C's `{ }`.
- An item that starts with `[` is a nested array unless `=` follows
  it, which makes it a designator.
- Fewer elements than the count leave the rest zero, as in C.
  - More are an error (#647), where C only warned and dropped them:
    `[i64](3) holds 3 elements, and this gives 4`.
- An element is of the array's kind (#752), as a struct's member is of
  its own (#741): `var a:[i64](2) = [1, "a"]` is `an element of
  [i64](2) is an i64, and this is text`, where it was C's error.
  - A number where an element that is a struct goes, `[5]` of a
    `[point](1)`, is the same error, where C went on inside the struct
    with it and built the program.
  - An element of a function type is a function of that type (#748).
- an array literal whose items are all of one inferred type is an array
  of them (#48):
  - `let a = [1, 2, 3]` is `[i64](3)`, `[1.5, 2.0]` is `[f64](2)`,
    `[[1, 2], [3, 4]]` is `[[i64](2)](2)`, and `[p, q]` of two points
    is `[point](2)`;
  - so is `[T](n)`, and an array's compound literal declares the array
    itself (#49)

### `[T](n)`: a zero-filled array

`[T](n)` is a value: n elements, all zero. The count may be a constant
or, for a local `var`, a value C computes at run time (C's variable
length array, declared and then zeroed with `memset`):

```swift
var n:int64 = 80
var z = [uint8](256)              // uint8_t z[256] = {0}
var line = [uint8](n)             // uint8_t line[n]; memset(line, 0, sizeof line)
let t = [float64](3)               // a let of a constant count is fine
```

A `let` of a count computed at run time is an error, since C cannot fill
a `const` array after declaring it.

- A member and a row that are arrays take it too (#773), and a compound
  literal: `var g:grid = {[i64](2)}`, `[[i64](2), ([i64])[5, 6]]`.
- It is of the array's shape, its element and its count: `var a:[i64](2)
  = [i64](3)` is `'a' is a [i64](2), and this is [i64](3)`, and a
  compound literal's alike, where kelvinc took any.
  - An array of no count written takes it: `var a:[i64] = [i64](2)` is
    two elements.
- An array of a count computed at run time takes zeros alone (#779):
  `var v:[i64](n) = [1, 2, 3]` is `an array of a count computed at run
  time takes no elements in C: give them one by one, a[i] = ...`,
  where it was C's error.
  - A count is C's constant where it is a number written, `sizeof`, an
    enumerator, or these by `+ - * / %`; a let's name is none, though
    a C compiler may fold it.
- A count is an integer (#783): `var v:[i64](3.0)` is `an array's count
  is an integer, and this is f64`, text's and a struct's alike, where
  it was C's error.
- Zeros of a count computed at run time, `[i64](n)`, are an array's
  own, `var a:[i64](n)`: where a pointer goes they are `[i64](n) of a
  count computed at run time is no value in C: declare the array,
  'var a:[i64](n)', and give it` (#800). Zeros of a count written,
  `[i64](3)`, go where a pointer goes.

### `.count` and `.size`

`a.count` is the number of elements, set when the array is made and
never changed; `a.size` is the bytes, `a.count * sizeof(T)`. Both hold
for a variable length array, since `sizeof` is computed at run time
there. A `var` array's elements may change; a `let` array's may not.

- An array of empty structs, `[none](4)` of `struct none { }`, has size
  0, so `sizeof(a) / sizeof(a[0])` would be 0 / 0 (#499).
  - Its count is its declared length: `.count` is 4, and `for`, `print`,
    a template, `.pretty` and `Array(a)` take 4 elements.
  - So that length is a constant: `[none](n)` of a local `n` is an
    error.

<!-- fragment -->
```swift
for i in 0..<a.count { a[i] = a[i] * 2 }
```

### Arrays and pointers

Kelvin prefers arrays to pointers where it can, but an array is C's:

- **A parameter `a:[i64]`** is a pointer in C, so `a.count` there is an
  error: pass the count beside the array, `let sum(a:[i64], n:i64)`.
  - A `let` parameter written with a count, `xs:[i32](4)`, is walked by
    `for x in xs` up to that count.
- **`var p := a`** is the pointer C makes of the array, and `p^` is
  `a[0]`. A declaration without a type does the same: `let ap := arr` is
  a pointer, since C does not copy an array into a variable.
- **A constant index outside a fixed array** is an error (#661):
  `a[5]` of `[i64](3)` is `index 5 is past the end of [i64](3): its
  indices are 0 to 2`, and `a[-1]` is before its start.
  - An index that is no constant is unchecked, as C has it.
- **An array is not set whole** (#648): `a = b`, `a = [3, 4]`,
  `s.a = b` and `a += 1` are kelvinc's error, `an array is not
  assigned: assign its elements, a[i]`, where they were C's.
  - Nor is one declared with another (#767): `var a:[i64](2) = b`, a
    member's `{b}`, a row's `[[1, 2], b]`, a pointer and `nowhere`
    are the same error, where they were C's.
    - `var a := b` is a pointer to `b`'s elements.
    - A value of another kind is said by its kind (#772), the array
      as it is written: `var a:[i64](2) = o` of a struct is `'a' is a
      [i64](2), and this is pt`.
  - A case of an enum with values that holds an array is set whole,
    `v.c = [7, 8]` (#360).
- **A compound literal** of an array, `([i32])[10, 20, 30]`, declares
  the array itself in `let c = ([i32])[10, 20, 30]`, and is a pointer
  where one is declared (`let q:i32^ := ([i32])[1, 2]`).
  - Compound literals are not casts, and they work as in C for any
    type, including typedef names with suffixes, and under `sizeof`:
    `(point){.y = 7}`, `(div_t){.quot = 3, .rem = 1}`.
  - An array's takes `[...]` (#48), and `[T]` counts its items:
    `([size_t])[1, 2]`, `sizeof ([i32])[1, 2, 3]` is 12,
    `for x in ([i32])[5, 6, 7] { }`.
    - A variable of `[T]` with no value has no count, and is an error
      (#762): `var v:[i64]` is `[i64] takes its count from its
      elements: write [i64](N), or the elements`, where it was C's.
- **A list is not a value:** where C expects a value, as for
  `memcpy(buf, ['a', 'b'], 2)` or `show([1, 2])`, write a compound
  literal, `([u8])['a', 'b']`. kelvinc says so, rather than taking the
  list for a function.
- **`.cstr`**: arrays have none, since C arrays are not values; index
  them, or put them in a struct, whose text shows them as `[a, b]`.
- **Printed**, a fixed array is `[a, b]`, as inside a struct, so that it
  pastes back: by `print`, a template and `.pretty` (#481).
  - A `[u8](N)` is a C buffer, shown as its text.
- **`.isNull`**, `.addr` and `.hex` are not for arrays, which are never
  null: write `(&a[0]).addr`.
- **An array of functions** is `[(i64):i64](4)`, an `Array<(i64):i64>`
  grows, and a `Dictionary<String, (i64):i64>` is a dispatch table
  (#403); see [functions.md](functions.md#function-types-t-ur).
- **`Array(a)`** copies a fixed array into a growable one, and
  `Array([1, 2, 3])` makes one of the elements written, and
  `Array([[1], [2, 3]])` an Array of Arrays (#57, #58).
  - `$[1, 2, 3]` is the value and `$[i64]` the type, for short
    (#62, #64).

### `Array<T>`: a growable array on the heap

A fixed array lives where it is declared and never grows. `Array<T>`,
or `$[T]` for short, is a growable array on the heap (#57), an owner:
freed when its block ends, moved by `return` and by passing, copied
only by `.copy()`, borrowed as a pointer. The rules are in
[ownership.md](ownership.md); this is the summary, and
[literals.md](literals.md) puts `[0, 1]` and `$[0, 1]` side by side.

<!-- fragment -->
```swift
var xs = $[1, 2, 3]              // Array<i64>, from the elements; Array<i64>() is empty
xs += 4                          // append; also xs.append(4)
xs += &ys                        // ys's elements, copied; xs += make() moves an Array in
xs.insert(0, 100); xs.remove(1, 2); let last = xs.pop()
println(xs.count, " ", xs[0], " ", xs.capacity)   // xs[i] is checked: out of range ends the program
for x in xs { }                  // each element, a let
var m:$[[int64]] = $[[1, 0], [0, 1]]   // Arrays of Arrays; of Strings, Bytes, Dictionaries, structs that own
var names = $["ann", "bob"]      // Array<String>: the $ makes the text inside Strings (#616)
var rows = $[["a"], ["b", "c"]]  // Array<Array<String>>, at any depth
var cs:$[cstr] = $["x", "y"]     // Array<cstr>: a written type wins
let ys = Array(fixed)            // a copy of a fixed array; Array(&xs) a copy of an Array
```

- **Making one:** `$[a, b, c]` or `Array([a, b, c])` with `T` inferred
  from the elements.
  - **The `$` reaches every literal inside it** (#616): text becomes a
    String, as `$"..."` would make it, so `$["a", "b"]` is an
    `Array<String>`, and a `[...]` within is an Array in turn, so
    `$[["a"], ["b"]]` is an `Array<Array<String>>`.
    - A template, `` `n=${n}` ``, and `"""..."""` become Strings too,
      and a `{k: v}` within is a Dictionary, as `${k: v}` is.
    - What is no literal keeps its type: a variable, a call's result,
      and an argument inside a call, `$[f("a")]`.
    - Where the type is written, it wins: `var cs:$[cstr] = $["x"]`
      is an `Array<cstr>`, and so is `$["y"]` assigned to `cs`, given
      to a parameter, returned from a function or set in a member of
      that type; and `Array(["a"])`, with no `$`, is too.
    - `$[$"a", $"b"]`, which wrote each `$`, is the same Array.
  - `Array<T>()`, `Array<T>(n)` of n zero elements.
  - `Array(a)` of a fixed array, `Array(&other)` a copy.
    - Anything else is an error that says so (#771):
      - `Array<i64>("a")` is `Array<i64>(n) takes a count, and this is
        text`;
      - `Array<i64>(&x)` of a number is `Array<i64>(&a) copies an
        Array<i64>, and this lends i64`;
      - `Array<i64>(b)` of a `[f64](3)` is `Array<i64>(a) takes a fixed
        array of i64, and this is [f64](3)`.
  - A declaration without a value is empty.
- **Methods:** `append` (also `+=`), `insert`, `remove`, `pop`, `clear`,
  `reserve`, `compact`, `copy`.
  - An Array has `+=` alone (#763): `xs -= v` is `an Array has no
    '-=': remove elements with xs.remove(i, n)`, where it was C's
    error.
  - **A borrow of one element,** `xs += &x`, `xs.append(&x)` or
    `xs.insert(i, &x)`, appends a copy of `x`, which the Array owns
    (#206): what `xs += x` of an owner says to write.
  - **A borrow of an Array of the same type,** `xs += &ys`, appends a
    copy of each of its elements.
  - **One element** is of the element type (#256), as in a typed
    `$[...]` and by `xs[i] = v`: text becomes a String,
    `ws.append("lit")`, and a `T` or `none` an Optional,
    `os.append(4)`; another type is an error, `an element of
    Array<String> is a String, and this is a number`.
  - So of a fixed array's element, `a[0] = "x"` of an `[f64]`: `an
    element is an f64, and this is text`, in kc as in kelvinc (#881).
  - **Properties** `count`, `capacity`, `at` (the elements as a `T^`),
    `size`, `typename`.
- **Slices** (#68): `xs[lo..<hi]`, `xs[lo...hi]`, `xs[lo...]` to the
  end, `xs[..<hi]` and `xs[...hi]` from the start, and `xs[r]` of a
  Range value, `let r = 1..<3` (#377, [ranges.md](ranges.md)).
  - Each is a new Array of copies of those elements, which a variable
    then owns.
  - A range past the count ends the program with a message.
- **`xs.gather(ix)`** (#617) is a new Array of the elements at the
  indices `ix`, in `ix`'s order, each copied:
  `$["a", "b", "c"].gather($[2, 0, 2])` is `["c", "a", "c"]`.
  - Of any element type, a struct of the program's too, and an index
    may repeat or be left out.
  - `ix` is a `$[i64]` or an `[i64](N)` (#618): a variable's or a
    member's, `let ix = [2, 0]`, or written in place,
    `xs.gather([2, 0])`.
    - A parameter `a:[i64]` is a pointer in C, with no count, and is an
      error that says so.
  - `ix` is looked at, not moved; one an expression gives is held and
    freed after, as the receiver is.
  - An empty `ix`, `$[]` or `[]`, gives an empty Array.
  - An index out of range ends the program, as `xs[i]` does: `kelvin:
    index 3 is out of range: the Array has 3`, and a negative one is
    named as itself, `index -1` (#618).
  - It is how a program turns the indices `<Combinatorics>` gives into
    its own elements ([combinatorics.md](combinatorics.md)).
- **Elements** are any value type, owners included, which the Array
  then owns: a `Bytes`, a `String`, an `Array`, a `Dictionary`, a struct
  or an enum with values that owns. A fixed array is not an element.
- **One index:** `xs[0, 1]` is kelvinc's error, of an Array, a
  Dictionary, a String, a Bytes, a fixed array and a pointer alike
  (#627): `a subscript takes one index, and this gives 2`; C read the
  comma as its operator, or gave an Array's function too many
  arguments. A subscript of the program's may take more (#136).
- **Assigning to an element** makes the value first (#205):
  `xs[i].f = g()` calls `g`, then finds `xs[i]`.
  - `g` may grow `xs` and move its elements, which C, finding the place
    first, would write where they were.
  - The same holds for `+=` and the rest, for a `Bytes`'s bytes, and for
    the arguments of a method of an element: `xs[i].name += f()`.
- **Text:** `print(xs)` shows `[1, 2, 3]`, and `xs.pretty` the same
  indented, a line for each element (#123, #124); Strings inside are
  quoted. `${xs}` in a template is the same text (#125), cut to the
  template's room, and whole in `` $`...` ``.
- **`xs.map(f)`**, **`xs.map { ... }`** (#182) is a new Array of `f`
  of each element, of whatever type `f` gives, an owner too: `xs.map
  { $0 * 2 }`, `names.map { $0.count as int64 }`, `xs.map(label)`.
  - An element that is an owner is lent to an anonymous `f` (#244): a
    let the Array keeps, read, never moved, so `names.map { $0.count }`
    copies nothing; `xs` stays as it was.
    - Returning it as it is, `names.map { $0 }`, is an error that says
      `$0.copy()`; a parameter written `var`, `(var s:String)`, asks
      for a copy of its own, to change.
    - A named `f` owns its parameter by its signature, so it is given
      a copy.
  - The result of a one-expression function is inferred as for an
    Optional's `.map`, and from arithmetic too where its operands are
    of one number type, or that type and a literal: `$0 * 2` of an
    `int64` is an `int64`. Otherwise write it, `{ (n:int64):float64 in
    ... }`.
  - Maps chain (#183): an Array an expression gives is mapped and then
    freed, `xs.map { $`${$0}` }.map { $0 + $"+" }`, `make(4).map { ... }`.
- **`xs.filter { ... }`** (#184) is a new Array of the elements the
  function says true for, `xs.filter { $0 % 2 == 0 }`, `xs.filter(even)`.
  - What the function returns is a `bool` (#239), as any function's
    of a `bool` result (#240): `{ $0 + 1 }` or `{ x in x }` of numbers
    is an error that says to compare, as in `x != 0`.
- **`xs.prefix(n)`** and **`xs.prefix { ... }`** (#372), Haskell's
  `take` and `takeWhile`, are a new Array of the first `n` elements, or
  of those before the first the function says false for.
  - `n` past the count gives them all; 0 or less, none.
  - An owner element is copied in, and lent to an anonymous function,
    as filter's is (#244).
  - An Array an expression gives is freed after, so it chains:
    `xs.map { $0 * 2 }.prefix(3)`.
- **`xs.reduce(init) { ... }`** (#184) is the value of the function of
  the value so far and each element, from `init`, of `init`'s type:
  `xs.reduce(0) { $0 + $1 }`, `xs.reduce(0, add)`, `names.reduce($"")
  { (s:String, n:String):String in s + n }`. An owner `init` in a
  variable moves in.
- All three lend an owner element to an anonymous function, and give a
  named one a copy (#244); reduce's value so far moves in and out, as
  before. They chain: `xs.filter { $0 > 1 }.map { $0 * $0 }.reduce(0)
  { $0 + $1 }`.
- **`xs.flatMap { ... }`** (#308) is the Arrays its function gives each
  element, concatenated, which makes an Array a monad: `xs.flatMap {
  Array<int64>([$0, $0 * 10]) }`, `names.flatMap(words)`.
  - The function gives an Array, else an error that says `.map` takes
    it; an element is lent as `.map`'s is (#244).
  - In an anonymous function `$[...]` is a parameter, `$[0]`: write the
    Array it gives `Array<T>([...])`.
- **`xs.sort()`** sorts a `var` Array in place, and **`xs.sorted()`**
  gives a new one (#185), `$[3, 2, 1, 0].sorted { $0 < $1 }` is
  `[0, 1, 2, 3]`.
  - A comparator, `{ $0 > $1 }` or a named `(T, T):bool`, says whether
    its first goes before its second; without one, `<`: a number's,
    a codepoint's too, the bytes of a String, a Bytes or a `cstr`,
    which for UTF-8 is codepoint order, or a struct's own `let <(a:T,
    b:T):bool`. An element with none is a compile error.
  - **An anonymous comparator is lent the elements** (#242), as map's
    function is (#244), one it writes `var` a copy: its
    parameters are lets the Array keeps, read and never moved, so
    sorting Strings by `{ a, b in a.count < b.count }` copies nothing.
    - Passing one on by value, or returning it, is an error that says
      to borrow or copy, as of `for x in xs`'s `x`.
    - A named function owns its parameters by its signature, so it is
      given copies; one taking borrows, `(a:String^, b:String^)`, is
      not a comparator of Strings.
  - The sort is stable: elements the comparator does not order keep
    their order. Owner elements are moved, not copied, but for a named
    comparator, which gets copies.
  - `.sorted()` of an Array an expression gives sorts it and hands it
    back, so it chains: `xs.sorted { $0 > $1 }.map { $0 * 10 }`.
- **`xs.reverse()`** reverses a `var` Array in place, and
  **`xs.reversed()`** gives a new one (#186), `$[1, 2, 3].reversed()` is
  `[3, 2, 1]`; `.reversed()` of an Array an expression gives reverses
  that one, so it chains: `xs.sorted().reversed()`.
- **`xs.join(sep)`** and **`xs.joined(sep)`**, one method (#461), give a
  new String of the elements with `sep` between them.
  - Each element is its text as a template shows it, `${x}`: numbers,
    bools and text as they are, a String unquoted, a struct by its
    `.cstr`, an Optional as `some(5)`, an Array as `[1, 2]`.
  - `sep` is a `cstr` or a String in a variable, evaluated once; with
    none, `xs.joined()`, the elements are joined with nothing between.
  - Of an Array an expression gives, that one is held and freed after.
  - `$[1, 2, 3].join(", ")` is `"1, 2, 3"`, and `$["a", "b"].joined()`
    is `"ab"`.
- **`a0 == a1`** (#247): as many elements, each equal to the one in
  its place by its own `==`; `!=` the opposite.
  - The two are of one element type; others are an error.
  - The elements compare as a Dictionary's values do (#235): numbers,
    `bool`, text, an Optional, a Result or an enum with
    values whose values compare, a pointer, and an Array or a
    Dictionary whose elements compare. A struct has no `==`, so an
    Array of them is an error.
  - One an expression gives is held while compared (#187).
  - There is no `<`: an Array has no order.
- **Searching** (#248): `xs.contains(x)` is whether `x` is there, a
  `bool`; `xs.firstIndex(x)` and `xs.lastIndex(x)` where it is first
  and last, an `i64?`: `some(i)`, or `none` where it is not there.
  - `x` is compared by the elements' `==`, as `a0 == a1` compares
    them, so elements without `==`, a struct's, are an error that says
    to give a function.
  - `x` is of the element type: a String takes text,
    `ws.contains("b")`; an Optional a `T` or `none`. Else it is an
    error, `'.contains' of Array<i64> looks for an i64, and this is
    text`.
  - An owner given, `ws.contains(s)`, is looked at, not moved; one an
    expression gives is held and freed after.
  - Of a function, `xs.contains { $0 > 2 }`, `xs.firstIndex(even)`,
    the first or last element it says true for, a `bool` as filter's
    (#239). An element is lent to an anonymous function and given to
    a named one as a copy, as filter's (#244).
  - `xs.firstIndex(x) ?? -1` gives -1 where it is not there, and
    `if let some(i) = xs.lastIndex(x)` binds the index.

## Where it lives

A fixed array is the core, C's own, with nothing linked. `Array<T>` is the prelude's: its C comes from `kelvin_prelude.h`, instantiated for each `T`, and `libkelvin` is linked without an import.

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| a fixed array `[T](N)` | `.count` | the elements, `sizeof(a) / sizeof(a[0])`, a VLA's too (#49); of elements of no size, the declared length (#499) |
| | `.isEmpty` | whether it has no element, `.count == 0`, a `bool` (#434) |
| | `.size` | the bytes |
| | `.align` | its elements' alignment, `alignof` (#395) |
| | `.typename` | `[i32](4)` |
| | `a[i]` | an element, unchecked, as C has it; a constant index outside it is an error (#661) |
| | `for x in a` | each element |
| | `.pretty` | its text indented, a line for each element (#481) |
| | printed | `[a, b]`, as inside a struct; a `[u8](N)` its text (#481) |
| | `var p := a` | the pointer C makes of it |
| `Array<T>`, `$[T]` | `.count`, `.capacity` | the elements held, and the room |
| | `.isEmpty` | whether it holds no element, `.count == 0`, a `bool` (#434) |
| | `.at` | the elements, a `T^` borrow, unchecked |
| | `xs[i]` | an element, checked: out of range ends the program |
| | `xs[lo..<hi]`, `[lo...hi]`, `[lo...]`, `[..<hi]`, `[...hi]` | a slice, a new Array (#68) |
| | `xs[r]` | a slice by a Range value, a new Array (#377) |
| | `.gather(ix)` | a new Array of the elements at the indices of a `$[i64]` or an `[i64](N)`, in its order, each copied (#617, #618) |
| | `.append(x)`, `+=` | an element; `&x` of one, copied (#206); `&other` of an Array, its elements copied; or an Array an expression gives (moved in) |
| | `.insert(i, x)`, `.remove(i, n)`, `.pop()` | changes, in place; `insert` copies `&x` as `append` does (#206); `pop` gives the last element |
| | `.clear()`, `.reserve(n)`, `.compact()` | changes, in place |
| | `.copy()` | a new Array, each element copied |
| | `.map(f)`, `.map { ... }` | a new `Array<U>` of `f` of each element, `U` whatever `f` gives (#182) |
| | `.filter(f)`, `.filter { ... }` | a new `Array<T>` of the elements `f` says true for (#184) |
| | `.prefix(n)`, `.prefix { ... }` | a new `Array<T>` of the first `n` elements, or of those before the first `f` says false for (#372) |
| | `.reduce(init, f)`, `.reduce(init) { ... }` | `f` of the value so far and each element, from `init`, of `init`'s type (#184) |
| | `.flatMap(f)`, `.flatMap { ... }` | the Arrays `f` gives each element, concatenated, a new `Array<U>` (#308) |
| | `.sort()`, `.sort(f)`, `.sort { ... }` | sorts a `var` Array in place, by `f`, true where its first goes before its second, or by `<` (#185) |
| | `.sorted()`, `.sorted(f)`, `.sorted { ... }` | a new sorted Array, the same way; of an Array an expression gives, that one sorted (#185) |
| | `.reverse()` | reverses a `var` Array in place (#186) |
| | `.reversed()` | a new Array in the other order; of an Array an expression gives, that one reversed (#186) |
| | `.join(sep)`, `.joined(sep)`, `.joined()` | a new String of the elements as `${x}` shows them, `sep` between, a cstr or a String; one method of two names (#461) |
| | `a0 == a1`, `a0 != a1` | as many elements, each by its `==` in order, a `bool` (#247) |
| | `.contains(x)`, `.contains { ... }` | whether `x`, or an element the function says true for, is there, a `bool` (#248) |
| | `.firstIndex(x)`, `.lastIndex(x)`, `.firstIndex { ... }`, `.lastIndex { ... }` | where the first or last of them is, an `i64?`: `some(i)` or `none` (#248) |
| | `for x in xs` | each element, a let the Array owns |
| | `print(xs)`, `xs.pretty` | `[1, 2, 3]`; the same indented, a String elsewhere (#123, #124) |
| | `.size`, `.typename` | 24, `Array<i64>` |

No `.cstr` for either: `print` shows an `Array<T>`, and `.pretty` is its
text, indented (#123, #124). `map`, `filter`, `reduce`, `sorted` and `reversed` take
an Array an expression gives too, so they chain, and lend an owner
element to an anonymous function, a named one getting a copy (#244). The
general properties are in
[properties.md](properties.md), the ownership rules in
[ownership.md](ownership.md).

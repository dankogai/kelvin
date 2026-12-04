# Structs

Members of their own types under one name: C's struct, which takes
methods and operators.

## Synopsis

```swift
struct point { x: int32; y: int32 }
extend point {                                  // Self is point
    let dist2():int64 { .x * .x + .y * .y }     // a method: .x is self.x
    static let +(a:Self, b:Self):Self { (Self){a.x + b.x, a.y + b.y} }   // an operator
}
var p:point = {3, 4}        // C: struct point p = {3, 4};
let q = (point){.y = 7}     // a compound literal; q is a point
println(p, " ", p.dist2(), " ", p + q)   // {x: 3, y: 4} 25 {x: 3, y: 11}
```

## Description

A struct is declared as in C, with members written `name: type`, and is
a type by its bare name. This document has the declaration, the
initializers, the derived text, methods and operators. Unions follow
the same rules; see [unions.md](unions.md).

### Declaring

```swift
struct point { x: int32; y: int32 }
struct node {
    value: int64
    next:  node^            // the bare name, inside its own struct too
}
var p:point = {3, 4}        // C: struct point p = {3, 4};
let q = (point){.y = 7}     // a compound literal; q is a point
```

- **Struct and union members** are written `name: type`, ended by `;` or
  a new line, with no keyword: `struct p { x: i32; y: i32 }`.
  - A struct holds itself by a pointer, `next: node^`, or in an
    `Array<node>`, never by value (#659): `next: node`, a `node?`, a
    `[node](2)`, or another struct that holds it so, is an error that
    says so, as no size fits it.
- **A struct, union or enum is a type by its bare name** (#29), as if C
  had `typedef struct point point;`.
  - `var p:point`, `next: node^` inside `struct node`, `sizeof(point)`,
    `(point){1, 2}`, `c:color` for `enum color`. `struct point` still
    works too.
  - kelvinc resolves the name itself and writes `struct point` in the
    C, so a variable or function may share the name; in an expression
    the name is that variable, from its own declarator on, as in C.
  - In `sizeof(name)`, a function of the same name does not count
    (`sizeof(node)` inside a constructor `node()` is the struct's
    size).
  - A struct from a C header has a bare name once Kelvin declares it,
    as in `struct timespec`, but in `sizeof` write
    `sizeof(struct timespec)`, since headers give such names to
    functions and variables too (`stat`, `timezone`).

### Defined inside: `shape.size`

A struct, a union or an enum may be defined inside a struct or a union
(#389), as in Swift:

```swift
struct shape {
    enum kind { round; sides: int64 }
    struct size { w: float64; h: float64 }
    k: kind                          // bare inside shape
    s: size
}
let shape.size.area():float64 { return .w * .h }
let shape.grown():size { return {.s.w * 2.0, .s.h * 2.0} }
var a:shape = {shape.kind.sides(4), {2.0, 3.0}}
let b:shape.size = a.grown()         // a path outside
println(a, " ", b.area(), " ", b.typename)   // {k: sides(4), s: {w: 2.0, h: 3.0}} 24.0 shape.size
```

- **Its name is bare** inside the one it is defined in: in its members,
  in the other types defined there, and in the methods, attributes and
  `extend` of each.
- **Outside, it is a path:** `shape.size` as a type, `shape.kind.round`
  and `shape.kind.sides(4)` as values, `shape.size.unit()` for a
  function of the type.
  - A bare `size` there is an error that names the path.
  - A path goes as deep as the definitions do: `a.b.c`.
- **Its methods** are declared on the path: `let shape.size.area()`,
  `static let shape.size.unit()`, `extend shape.kind { ... }`.
- **Its text and `.typename`** spell the path: `shape.size`,
  `Array<shape.size>`, `<union shape.bits>`.
- **In C** it is a type of the top level, `struct shape__size`, written
  before the one it is defined in.
  - A type the program names `shape__size` too is an error: rename one.
- **A C enum** defined inside keeps C's enumerators: `light` is a
  constant of the program, as in C, and only the type's name has a
  path.
- **Inside a function**, see the next section (#391).

### Defined in a function

A struct, a union or an enum may be defined in a block (#391), as in C
and Swift:

```swift
let area(w:float64, h:float64):float64 {
    struct rect { w: float64; h: float64 }
    enum unit { mm, cm }
    let r:rect = {w, h}
    let u = cm
    return u == cm ? r.w * r.h : 0.0
}
println(area(2.0, 3.0))                 // 6.0
```

- **Its name is the block's**, from its definition to the block's end,
  in the blocks inside it, and in anonymous functions written there.
  - It hides a type of the top level of the name, and an inner block
    may define another.
  - A name defined twice in one block, or used after its block ends,
    is an error.
- **Everything a type has**, it has: initializers, text and
  `.typename`, which spell its own name, `Array<rect>`, types defined
  inside it (#389), cases of an enum with values.
- **A C enum's enumerators** are the block's too, as in C: `cm` is
  known to the block's end, and hides a constant of the top level.
- **In C** it is a type of the top level under a name of kelvinc's own,
  `struct _kv_area_rect`, with a number for another of the name in the
  same function, written before the function, with its enumerators
  named so, `_kv_area_cm`.
  - So a member's array counts by a number, not by a local of the
    function, which C does not know there.
- **Not yet:** a method of such a type, `let rect.m()` inside the
  function, is an error: define the type at the top level, or write a
  function that takes it.

### Without a tag: `{x:f64, y:f64}`

A struct may be written where a type goes, by its members alone (#59):

```swift
var v:{x:float64, y:float64} = {3.0, 4.0}
let norm(v:{x:float64, y:float64}):float64 { return v.x * v.x + v.y * v.y }
var a = ({x:float64, y:float64}){1.0, 2.0}      // a compound literal
var n:{p:{x:float64, y:float64}, tag:int32} = {{5.0, 6.0}, 7}
var xs = Array<{x:float64, y:float64}>()
println(v.typename)                     // {x: f64, y: f64}
```

- **The members** are written as a struct's, `name: type`, separated by
  `,`, `;` or a line break, and at least one is needed.
- **One spelling is one type:** every `{x:f64, y:f64}` in a program is
  the same struct, so a value passes between them, while `{x:f32}` and
  `{y:f64}` are other structs.
  - A struct takes a value of its own type, and kelvinc says so by the
    Kelvin spellings when the two differ, tagged or not.
- **Everything a tagged struct has**, it has:
  - members, `{...}` initializers with designators;
  - the derived text (`v.cstr`, `${v}`), `.size` and `.typename` (its
    spelling);
  - use as a parameter, a result, a member, an element of an array or
    an `Array<T>`, behind a pointer;
  - and members that own, freed with it (#54).
- **In C** it is a tagged struct kelvinc names, `struct _kv_anon1`, with
  its spelling in a comment, declared before the top-level declaration
  that first writes it.
  - The names `_kv_...` are kelvinc's, and are not written in Kelvin.
- **A union** with no tag is `union{i:i32, f:f32}` (#60), and an enum
  with values `enum{i:i32, f:f32}` (#61): see [unions.md](unions.md)
  and [enums.md](enums.md).
- **Methods and operators** on one name it by its spelling (#121):
  `let {x: f64, y: f64}.norm2():f64 { ... }`, and
  `let +(a:{x: f64, y: f64}, b:{x: f64, y: f64}):{x: f64, y: f64}`.

### Initializers

A struct is initialized with `{...}`, as in C, with C's designators:
`{3, 4}`, `{.y = 7}`, `(point){1, 2}`.

- An array inside it takes `[...]` (#48): `{1, [7, 8, 9], {5, 6}}` for
  a struct of a number, an array and a struct.
  - Where kelvinc sees the type, `[...]` for a struct is an error with
    a hint; see [arrays.md](arrays.md).
- A string fills a byte array member, and a value of the struct's own
  type fills a struct member.
- A member takes a value of its kind, as a parameter does (#741):
  `{1, "two"}` of two numbers is `'y' of point is an i64, and this is
  text`, where it was C's error.
  - An array member takes `[...]`, its zeros, or text where its
    elements are bytes: a number there is `'name' of bag is a [u8](8),
    and this is a number`, where C went on inside the array with it.
  - A `true` where a struct goes is `'b' is a pt, and this is a bool`
    (#879), and so of a `cf64`, an element, an Optional's case and an
    argument, where it was C's error in kc.
- A struct's type in a sentence is spelled as Kelvin writes it (#879):
  `not box`, `(const P^)`, `of fig^`, `shape.size`, with no `struct`
  and no C name.
- `return {3, 4}` in a function that returns the struct takes its type
  too (#77), as does a `return {.y = 7}`.
- Fewer values than members leave the rest zero, as in C.
  - A value past the last member is an error (#647), where C only
    warned and dropped it: `p has 1 member, and this gives 2`.
- A designator names a member the struct has (#872): `{.y = 7}` of a
  struct with no `y` is `'y' is no member of point`, where it was C's
  error; `{.bool = 7}` and `{.f64 = 7}` too.
  - A designator may name a member's member (#877): `{.p.x = 1.0}`,
    each name a member of the one before, its value of the last's type.
    - Through a number, `{.n.x = 1}`, it is `'x' is no member of i32`.
- The struct's name called, `point(3, 4)`, is an error in Kelvin's
  words (#859), where it was C's: `'point' is a struct, not a
  function: write a value of it in braces, '{...}'`.
  - A function of that name, `let point(x:i64):point`, is called as
    any function is.

### Text

`p.cstr` is derived text, `{x: 3, y: 4}`, with nested structs and arrays
(`[a, b]`); a string field shows at most 60 bytes. A template shows a
struct the same way, and so do `print` and `println` (#122):
`println(p)` is `println(p.cstr)`. A struct may define its own text
(#53):

```swift
struct vector2d { x: float64; y: float64 }
let vector2d.cstr():cstr { `(${.x}, ${.y})` }            // .x is self.x
```

- The body is one template literal (a plain string literal counts),
  whose text kelvinc writes into the caller's buffer, sized from the
  template as every template is (#44).
- `v.cstr`, `${v}` in a template and the derived text of a struct that
  holds a `vector2d` all use it.
- It takes no parameters, gives a `cstr`, is read as a property,
  `v.cstr`, and a built-in type's text stays fixed.
  See [properties.md](properties.md).
- **Text of any length** is `let T.string:String { ... }` (#506), an
  attribute that builds a String, as a big number's digits need:

```swift
struct digits { n: i64 }
let digits.string:String {
    var s = $""
    for i in 0..<.n { s += "9" }
    return s
}
```

  - `print`, `println`, `` $`${v}` ``, `.pretty` and a value that holds
    one show it whole, however long.
  - `` `${v}` `` and `v.cstr`, whose room is bounded, cut it at 256
    bytes, as a String value's (*P56*).
  - A type gives its text once: `.string` and `.cstr()` together are an
    error.
  - In `extend T { }` it is `let string:String { ... }`.

### Methods

Every type can have methods. You define them Swift-style on a struct or
union, or on a built-in type, with an implicit `self` (passed by value);
`.x` is `self.x` in them, and `Self` is the type.
Attributes read without parentheses, type attributes, and an
`extend T { }` block that holds them all are in
[properties.md](properties.md#attributes-of-your-own-and-extend) (#130 to #133):

```swift
struct point { x: int32; y: int32 }

let point.dist2():int64 { .x * .x + .y * .y }             // .x is self.x
let point.sum():int64 { self.x + self.y }                 // the same, self written
let point.moved(dx:int32):Self {                          // Self is point
    var p:Self = self                                    // self is a let: a copy changes
    p.x += dx
    return p
}
let float64.half():Self { self / 2 }                        // Self is f64

let main():int32 {
    let p:point = {3, 4}
    println(p.dist2(), " ", p.cstr, " ", 3.0.half())   // 25 {x: 3, y: 4} 1.5
    return 0
}
```

- **A field is read, not called** (#882): `p.x(1)` of an f64 field is
  `'x' is a field of point, an f64, not a method: read it, 'p.x'`, and
  a case of an enum with values so, `s.circle()` is `'circle' is a case
  of shape, not a method: read it, 's.circle'`, where it was C's error.
  - A field of a function type is called, as before: `f.f(1)`.
- **`self` is a let** (#138): a method reads it and never changes it.
  - `self.x += 1` or `self = v` in a method is an error.
  - It is `const` in C, as any `let` is, so `&self` is a `const T^`.
  - A copy changes: `var p = self`, then `p.x += dx`.
  - A function has no `self`, nor has a global's value: `self` there
    is kelvinc's error, `'self' is the value of a method, an attribute
    or a subscript, and a function has no self` (#621), where it was
    C's.
  - What changes the caller's value is a var method, below, a `var`
    attribute's setter
    ([properties.md](properties.md#attributes-of-your-own-and-extend)),
    or a function that takes `T^`.
- **A var method**, `var T.m(...)` (#318), changes the caller's value:
  its `self` is the caller's var, as a setter's is.
  - In `extend T { }` it is `var m(...)`.
  - `.x += 1` and `self = v` go in it, and it calls let and var methods
    on `self`.
  - It is called on a var: a variable, a member, an element, or `p^`
    of a borrow that may change it, as in `c.bump(2)`.
    - On a let, through a `const T^`, or on a value a call gives, it is
      an error.
  - It is on a struct or a union of the program.
    - A built-in type's is an error.
    - So is `static var T.f()`: a function of the type has no self.
  - In C, it takes `T *` and is called by its own name, `T__m(&c,
    ...)`, never dispatched.
  - An iterator's `next` is one: see [iterators.md](iterators.md).
- **`.x` is `self.x`** (#139) in a method, an attribute, a setter and a
  subscript: a member, an attribute or a method, `.w * .h`,
  `.scaled(2.0)`, `.is(just)`.
  - In an initializer, `.x = v` is still a designator, and `.x` with no
    `=` is `self.x`: `return {.w * k, .h * k}`.
  - A function with no `self`, and a function of the type, say so.
  - An anonymous function in a method encloses nothing, so `.x` there
    is an error, as `self.x` is (#32).
  - A line that starts with `.x` is `self.x`, a statement of its own
    (#142), so `.is(just) ? .just : 0` may follow a `let` on the line
    before.
    - A chain over several lines goes inside parentheses there,
      `(.xs\n    .count)`, or on one line.
    - Where there is no `self`, a `.member` on a new line goes on with
      the expression before it, as always (#35).
- **`Self` is the type** (#140), Swift's `Self`, in a method and in
  every member of `T`: `let moved(dx:i32):Self`, `var p:Self = self`,
  `Self.origin()`; the details are in
  [properties.md](properties.md#attributes-of-your-own-and-extend).
- **Literals** take methods and properties too: `2.cstr`, `1.5.hex`,
  `(7:i64).inc()`.
  - Hex floats like `0x1.f4p+9` are still numbers.
  - Annotated values need parentheses: `(0.1:f32).cstr`.
- **`toString()` and `fmt()` are no methods** (#22): a value's text is
  `x.cstr`, and a String of it `String(x.cstr)` (#55).
  - Calling or defining either as a method is an error that says so:
   `p.toString()`, `let point.fmt(f:cstr):cstr`.
    - A built-in type's too: `extend i64 { let toString() ... }`, and
      a BigInt's `b.toString(16)`, which is `b.text(16)`
      ([bigint.md](bigint.md)).
  - Plain functions, variables and parameters may still be named
    `toString` or `fmt`, as in `let printf(fmt:const u8^, ...):i32`.
    - So may a field, read as `b.toString`.
- **`String` is a type** (#55), the prelude's text on the heap
  ([strings.md](strings.md)).
  - It is a keyword: a struct, a variable or a
    function named `String` is an error, `expected a name, found
    'String'`.
- **Dispatch** is chosen by the C compiler (`_Generic`), which brings these
  rules:
  - A method may be called before it is written (#505): kelvinc writes
    its prototype, `let point.area():f64`, where it is needed. A method
    may call itself.
    - A built-in type's too (#543): `let i64.later()`, `extend i64 { }`.
  - A method call cannot appear in a global initializer.
  - C's enums cannot have methods; an enum with values can (#61). A
    function of the type, `static let T.name()`, with no self, goes on
    any of them (#111, [functions.md](functions.md)).
  - C typedef names cannot be receivers, and neither can `cstr` or `any`.
  - `x.name(...)` is a method call only if some type in the file has a
    method `name`. Otherwise it calls through a field, as in C.
  - A number or a struct kelvinc sees, which has no method `name` where
    another type has one, is an error that names those types (#539):
    `u8 has no method 'over': it is a method of 'i64', 'i32', 'i16',
    'i8', 'BigInt'` of `#import <Rational>`. What only C sees is C's to
    refuse.
    - The types are in the order the program's files are read in
      (#849): its own, then what it imports, then the prelude's, math's
      before an `f128`'s.

### Operators: `let +(a:T, b:T):T`

A struct, a union or an enum with values (#121) may define
`+ - * / % == != < <= > >=`, `**` (#380), `& | ~ << >>` (#502), and
unary `-` and `~`, as functions
named by the operator, overloaded by their types as other functions are
(#42):

```swift
struct money { cents: int64 }

extend money {                                            // or alone: let +(a:money, b:money):money
    static let +(a:Self, b:Self):Self { (Self){a.cents + b.cents} }
    static let *(a:Self, k:int64):Self { (Self){a.cents * k} }
    static let -(a:Self):Self { (Self){-a.cents} }
    static let <(a:Self, b:Self):bool { a.cents < b.cents }
}

let main():int32 {
    let a:money = {150}
    var b:money = {275}
    b += a                                                // b = b + a
    println((a + b * 2).cents, " ", (-a).cents, " ", a < b)   // 1000 -150 true
    return 0
}
```

- An operator takes two values, or one for `-` and `~`, of which at
  least one is a Kelvin struct or union, and has a result.
  - `~` of two values is xor, as Kelvin's `~` between numbers is; of one
    it is the complement (#502).
  - `<<` and `>>` take what their parameters say: `let <<(a:T,
    n:int64):T` shifts by an integer.
  - The prefix `+` is not one to define: `+x` is `x`'s value where the
    type has a unary `-`, a copy of a variable's, and an error where it
    has none (#563, [operators.md](operators.md)).
  - `x op= y`, `+=` and the rest, is defined apart (#518), below.
  - Other operators (`!`, `&&`) cannot be defined.
  - An operator of the prelude's own types is the prelude's alone
    (#606): `let +(a:cf64, b:cf64):cf64` in a program is an error, where
    it did not link, as no `Kelvin.` says which of two operators is
    meant ([namespace.md](namespace.md)). One of other types stands
    beside it, `let +(a:cf64, b:vec):cf64`.
  - Precedence is C's, and `**`'s Python's, as Kelvin's `**` is
    ([operators.md](operators.md)); `x **= y` is `x = x ** y`.
  - A definition is a `let` at the top level, `let +(a:T, b:U):R`, or a
    `static let +(a:T, b:U):R` in `extend T { }` (#135), as Swift's
    `static func +`.
- `a op b` with a struct operand calls the operator its types fit, and
  is an error showing how to define one where none does.
  - Numbers keep C's operators.
  - C warns where a statement drops an operator's value, as in
    `m == a` (gcc not where C chooses the operator).
- An operator is lent an owner operand, which its caller keeps (#501),
  where #471 moved it in.
  - For a struct that owns, `a == b`, `a * a + b` and `c + c` leave `a`,
    `b` and `c` as they were; so do a member, `h.b + c`, a global and an
    element.
  - One an expression gives, `f() + b`, is held for the call and freed
    after it.
  - Inside, the operand is a let parameter: it does not change, moves
    into no function, and is returned as a copy, `return a.copy()`.
  - A `var` parameter, `static let -(var a:Self, b:Self):Self`, is given
    a copy of its own, which it may change and return.
  - A struct that owns nothing is only read.
- **`x op= y` of a type's own** (#518): `static let +=(a:Self^, b:U)`,
  or `let +=(a:T^, b:U)` at the top level, changes the value `a` points
  to, in place.
  - It takes two values, the first a pointer to a Kelvin struct or union
    that is no `const`, and gives nothing; another shape is an error that
    shows this one.
  - `x += y` calls it with `&x` and `y`, where its types fit; `x` is
    evaluated once, so it may be an element or a field, `xs[i] += y`.
  - `y` is lent, as an operator's operand is: one an expression gives is
    held for the call and freed after.
  - It is how a type that owns changes without a new value: BigInt's
    `s += i` keeps the limbs `s` holds ([bigint.md](bigint.md)).
  - Its C name is named by its types, as an operator's is:
    `_kv_add_assign_op__BigIntp__i64`.
- `x op= y` where the type defines no `op=` that fits is `x = x op y`,
  so `x` is evaluated twice and may not hold a call.
  - The same for an enum with values (#128), and for one that owns,
    `x` is read before what it held is freed, so `x += y` keeps its
    value; so does `x = f(x)`.
- Where only C sees an operand's type, C chooses as for functions, and
  a number of another type converts to the one operator that takes a
  number there (C reports `kv_no_such_operator` otherwise).

## Where it lives

The core. A struct is C's, with nothing linked; its derived text, `.cstr`, and a struct that owns are written with the prelude's functions, which `libkelvin` holds, linked without an import.

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| any struct kelvinc sees | `.member` | a field, a place |
| | `.cstr` | the derived text, `{x: 3, y: 4}`, or `T.cstr()`'s, or `T.string`'s cut at 256 bytes (#506) |
| | `.string`, where defined | its own text as a String, which print shows whole (#506) |
| | `.size`, `.type`, `.typename` | `sizeof`; the type; its name, or the spelling of one with no tag |
| | `.align` | its type's alignment, `alignof`, a `size_t` (#395); a field of the name wins; a member's `alignas(16)` (#396) raises it |
| | `.method(...)` | a method declared `let T.method()` |
| | `.method(...)` on a var | a var method declared `var T.method()`, which changes it (#318) |
| | `for x in v` | each value of an iterator's `var T.next():E?`, up to `none` (#318); see [iterators.md](iterators.md) |
| | `for x in v` of a Sequence | each value of the fresh iterator its `let T.makeIterator():I` gives (#321) |
| | `a + b` and the rest | an operator declared `let +(a:T, b:T):T` |
| | `a ** b` | an operator declared `let **(a:T, b:U):T` (#380) |
| | `a & b`, `a \| b`, `a ~ b`, `a << n`, `a >> n`, `~a` | an operator declared `let &(a:T, b:T):T`, and the rest (#502) |
| | `x += y` and the rest of `op=` | an in-place operator declared `static let +=(a:Self^, b:U)`, else `x = x + y` (#518) |
| a struct that owns | `.copy()` | a new struct, each owner member copied (#61) |
| | passing, `return` | a move; `=` is an error |
| | an operator's operand | lent, its caller's (#501) |
| | a local owner in a literal, `(T){r, 1}` | a move, as passing (#503); a member, `(T){p.name}`, is an error |
| with a `[u8]` member | its `.cstr` | up to 60 bytes of it |

A `.hex`, `.dec`, `.addr` or `.isNull` on a struct is an error. A field
with a property's name wins. The details are in
[properties.md](properties.md).

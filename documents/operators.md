# Operators

C's operators and C's precedence, with a few spellings moved.

## Synopsis

```swift
var x:int64 = 6
let p := &x                       // &x: C's address-of
p^ += 1                           // p^ dereferences, postfix: C's *p
println(x ~ 3, " ", 2 ** 3 ** 2)  // ~ is XOR, ** a power: 4 512
let b = x as uint8                // as converts: C's (uint8_t)x
println(b < 8 && x != 0)          // a bool: true
```

## Description

Kelvin keeps C's operators and C's precedence, with a few spellings
moved: `^` dereferences, `~` is XOR, `:=` assigns a reference, `as`
converts, and assignment, `++` and `--` are statements; `**` raises to
a power, Python's (#380). This document
is the table, highest precedence first; the other documents say what
each operator means for its types.

### Precedence, highest first

| Level | Operators | Kelvin | C |
|------:|-----------|--------|---|
| 1 | postfix | `p^`, `a[i]`, `f(x)`, `s.m`, `p^.m`, `x.prop`, `x.method()`, `p++`, `p--` (statements) | `*p`, `a[i]`, `f(x)`, `s.m`, `p->m`, `x++` |
| 2 | power | `a ** b`, right to left, its right operand a prefix's: `-2 ** 2` is `-(2 ** 2)`, `2 ** -1` is `2 ** (-1)` (#380) | `pow(a, b)` |
| 3 | prefix | `&x`, `-x`, `+x`, `!b`, `~n`, `!!n` (a bit's `bool`, #387), `try r` | `&x`, `-x`, `+x`, `!b`, `~n` (no `*p`, no `++x`) |
| 4 | conversion | `x as T`, `x:T`, `T(x)` | `(T)x` |
| 5 | `* / %` | `a * b` | `a * b` |
| 6 | `+ -` | `a + b` | `a + b` |
| 7 | `<< >>` | `a << b` | `a << b` |
| 8 | ranges | `a..<b`, `a...b`, `a...`, `..<b`, `...b`, a `Range<T>` (#373) | |
| 9 | `< <= > >=` | `a < b` (a `bool`) | `a < b` (an `int`) |
| 10 | `== !=` | `a == b` (a `bool`) | `a == b` |
| 11 | `&` | `a & b` | `a & b` |
| 12 | XOR | `a ~ b` | `a ^ b` |
| 13 | `\|` | `a \| b` | `a \| b` |
| 14 | `&&` | `a && b` (`bool`s) | `a && b` |
| 15 | `\|\|` | `a \|\| b` (`bool`s) | `a \|\| b` |
| 16 | `?? !!` | `x ?? d`, an Optional's value or `d` (#72); `d0 ?? d1` and `d0 !! d1` of Dictionaries, `d0`'s values kept or `d1`'s taken (#237); right to left, `a ?? b ?? 0` is `a ?? (b ?? 0)` (#251); `a ?? b` of two `T?` a `T?` (#252), of two Results a Result (#253) | |
| 17 | `?:` | `c ? a : b` (`c` a `bool`); `c ? v : none` where a `T?` is expected (#116) | `c ? a : b` |
| 18 | assignment (statements) | `=`, `:=`, `+=`, `-=`, `*=`, `/=`, `%=`, `<<=`, `>>=`, `&=`, `~=`, `\|=`, `**=` (#380); `??=`, `!!=` of Dictionaries (#237) and of an entry, `d[k] ??= v` (#243) | `=`, `+=`, ..., `^=` |
| 19 | `,` | `a, b` (in a `for` clause, an assignment list) | `a, b` |

So `6 & 3 == 3` is still `6 & (3 == 3)`, as in C, and `a + b as i64`
is `a + (b as i64)`: `as` binds tighter than every binary operator but
`**` and looser than the prefix ones, so `-x as u8` is `(-x) as u8`.

The binary operators group left to right, as C's, but for `??` and
`!!`, which group right to left, as Swift's `??` (#251): `a ?? b ?? 0`
is `a ?? (b ?? 0)`, the first value of the chain or 0. `**` groups right
to left too, as Python's: `2 ** 3 ** 2` is `2 ** 9`.

### What moved, and why

- **`p^`** dereferences, postfix (#3), so a chain reads left to right:
  `p^.m`, `p^[i]`, `pp^^`. `*` is only multiplication, and `*p` on a
  line of its own is an error with the hint; `->` too.
  - `^` of a number, a bool or a struct is kelvinc's error, where it
    was C's (#627): `'^' reads what a pointer points at, and 'n' is an
    i64`; a struct's member is `p.x`, a pointer's `p^.x`.
- **`a ~ b`** is XOR and `a ~= b` its assignment (#4), since `^` means
  pointer; unary `~` is still bitwise NOT, and `p^ = x` is always an
  assignment through `p`.
- **`%`, `&`, `|`, `~`, `<<` and `>>` are of integers** (#882): of an
  f64, an f32 or a clongdouble each is an error at the operator, where
  it was C's.
  - `x % 2` is `'%' is of integers, and this is an f64: fmod(x, y) is
    a float's remainder`; `x & 1` is `'&' is of integers, and this is
    an f64`; `x %= 2` says `'%'` so.
  - An f128's `%` is its `fmod` (#823).
- **`&x`** is C's address-of, with a `let`'s address pointing to
  `const`; see [pointers.md](pointers.md).
- **`x as T`, `x:T` and `T(x)`** replace C's cast, `(T)x`, which is an
  error with a hint; `T(x)` also reads a number from text (#36). See
  [integers.md](integers.md).
- **Comparisons, `&&`, `||` and `!`** give a `bool` and take `bool`s
  (#23): `if n` is an error that says `if n != 0`. See
  [flow-controls.md](flow-controls.md).
- **`=` and `:=`** are statements with no value (#26), `:=` for a
  reference and `=` for a value (#19).
  - So `a = b = 0` and `if (c = f())` are gone, and
    `while (c = getchar()) != EOF` is written with the call in the body.
  - A comma list of assignments runs left to right.
- **`p++` and `p--`** step a `var` pointer, as statements, postfix only
  (#51).
  - `i++` on a number is an error that says `i += 1`, and `++p` an
    error that says `p++`.
- **`a ** b`** raises `a` to the power `b`, as Python's (#380); C has
  no such operator, only `pow`.
  - It binds tighter than a prefix on its left, so `-2 ** 2` is -4, and
    its right operand may be one, `2 ** -x`.
  - It binds tighter than `as` and `x:T` too, so `x as f64 ** 2` is an
    error that says `(x as T) ** y`.
  - Of two integers it is an integer, of the base's promoted type, as
    C's `<<` gives, wrapping as `*` does; a negative exponent ends the
    program, and `0 ** 0` is 1. See [integers.md](integers.md).
  - Of a floating-point number it is C's `pow`: see
    [floatingpoint.md](floatingpoint.md); of `cf64` and `cf32`, `<math>`'s
    operator.
  - `x **= y` is `x = x ** y`.
- **`a..<b` and `a...b`** are ranges, in `for i in` (#28) and as values,
  `Range<T>`, with `a...`, `..<b` and `...b` (#373): see
  [ranges.md](ranges.md).
- **`.`** reaches a field, a method (`x.m()`), a property (`x.size`,
  `s.count`, `p.isNull`) and a type (`v.type`).
  - `x.name(...)` is a method call when some type defines the method, a
    field call otherwise. See [properties.md](properties.md).
- **`$0`, `$1`** are an anonymous function's parameters, and `{ ... }`
  after a call is its last argument (#32). See
  [functions.md](functions.md).

### Operators on structs

A struct or union may define `+ - * / % == != < <= > >=`, `**` (#380),
the bitwise `& | ~ << >>` (#502), and unary `-` and `~` (#42), as
functions named by the operator and chosen by their types:

```swift
struct money { cents: int64 }
extend money {
    static let +(a:Self, b:Self):Self { (Self){a.cents + b.cents} }
    static let <(a:Self, b:Self):bool { a.cents < b.cents }
}
```

Then `a + b`, `a < b` and `b += a` call them, with C's precedence; `!`
and `&&` cannot be defined.

- **`+x`**, the prefix, is not defined: it is `x`'s value where the type
  has a unary `-` (#563), as a `BigInt`, a complex number and a rational
  have.
  - It is a value and no place: of a variable a copy, and of an owner a
    new one, as `-x`'s is, so `let m = +n` of a `BigInt` is a new
    `BigInt`.
  - Of what an expression gives it is that value, so `+1n` is `1n`, and
    a `BigInt`'s `.hex`, `+0xffn`, pastes back.
  - A struct without a unary `-` has no `+x` either: an error.
  - A number's `+x` is C's, as before.

- **`x op= y`** is `x = x op y`, `x <<= n` too, where the type defines
  no `op=` of its own.
- **A type may define `op=`** (#518), as `static let +=(a:Self^, b:U)`:
  `x += y` then calls it with `&x` and `y`, and it changes `x` in place,
  with no new value made.
  - So does `-=`, `*=`, `/=`, `%=`, `**=`, `&=`, `|=`, `~=`, `<<=` and
    `>>=`.
  - BigInt's `+=` reuses the limbs `x` holds, as in `s += i`.
- An operator is lent an owner operand, which its caller keeps (#501): `a
  * a + b` and `c + c` leave `a`, `b` and `c` as they were.

See [structs.md](structs.md).

### Not operators

- `sizeof x` and `sizeof(T)` are C's; `x.size` is the same (#21).
- `alignof(T)` is C23's, C's `_Alignof`; `x.align` is a value's (#395).
- There is no `,` operator in an expression: a list of assignments is a
  statement, and a `for` clause takes one.
- There is no `?:` on templates' room: `c ? `a` : `b`` is text, and the
  longer arm sizes it (#44).

## Where it lives

The core. The operators are C's, placed and typed by kelvinc, with nothing linked; `==` on Strings and the Set algebra call the prelude's functions, in `libkelvin`.

# Integers

A whole number that says its size: `i8` to `i128`, `u8` to `u128`.

## Synopsis

```swift
var v:u64 = 10                        // no 10UL: the type is on the declaration
let n:i64 = 3
let b = u8(300)                       // a converter: the nearest u8, 255
let k = i64("42")                     // a converter of text reads it
let big:u64 = 1:u64 << 40             // C: 1UL << 40
println(v, " ", b, " ", k, " ", big)  // 10 255 42 1099511627776
println(n ** 4, " ", (-5).abs, " ", (-3).sign, " ", 255.hex)   // 81 5 -1 +0xff
println(i8.min, " ", i8.max, " ", u64.max)                     // -128 127 18446744073709551615
println(i64.random(1...6), " ", u8.random())                   // a die's roll, and any u8
```

## Description

Every number in Kelvin says its size. This document has the integer
types, their literals, the two ways to convert any number, how a
number is read from text, powers, `**` and `pow` (#380), `.abs`
(#381) and `.sign` (#382). Floats are in
[floatingpoint.md](floatingpoint.md), and `bool` in [bool.md](bool.md).
The text of a number (`n.cstr`, `n.hex`) is in
[properties.md](properties.md), and `print`'s view of it in
[printing.md](printing.md).

### Integer types always say their size

Each has a short name, `i64`, and a full one, `int64` (#151); the two
are one type, and either goes wherever a type does.

| Kelvin | C |
|--------|---|
| `i8` `i16` `i32` `i64` | `int8_t` `int16_t` `int32_t` `int64_t` |
| `u8` `u16` `u32` `u64` | `uint8_t` `uint16_t` `uint32_t` `uint64_t` |
| `i128` `u128` | `__int128`, `unsigned __int128`, which Kelvin needs (#828) |
| `int8` ... `int128`, `uint8` ... `uint128` | the same, by their full names (#151) |

`i128` and `u128` are always there (#828): Kelvin needs a C compiler
that has `__int128`.

- Every 64-bit target of gcc and of clang has it.
- A 32-bit target has not, and Kelvin does not build there: the
  prelude's header says so, the compiler's first error.
- The prelude is built on them: `BigInt`'s limbs are added and
  multiplied in a `u128`, and `f128` and the rationals reckon in them.
  - So `BigInt` cannot stand in for them where they are missing.
  - They would be Kelvin's own there, two `u64`s, as `f128` is: not
    made, listed in TODO.md.

C's `char`, `short`, `int`, `long`, `signed` and `unsigned` are errors
that suggest the Kelvin name, as `float`, `double` and `_Bool` are (see
[floatingpoint.md](floatingpoint.md) and [bool.md](bool.md)). As a result:

- There is no plain `char`. Use `u8`, or `i8` for signed bytes; see
  [cstr.md](cstr.md) and [strings.md](strings.md) for text.
- Each type has a full name too (#151): `int64` is `i64`, `uint8` is
  `u8`, the same type by another name, wherever the short one goes,
  `var n:int64`, `uint8(c)`, `x as int32`; its `.typename` is the short
  one.

Kelvin's built-in types need no header, and neither does `<stdint.h>`,
because the generated C includes it itself.

### Literals

Literals carry no size or type hints. C's suffixes `u`, `l` and `ll`
(`10UL`, `10u`, `10LL`) are errors, as `f` and `L` on a float are (see
[floatingpoint.md](floatingpoint.md)). The type belongs on the
declaration, or on the value as an annotation (`10:u64`):

| C | Kelvin |
|---|--------|
| `unsigned long v = 10UL;` | `var v:u64 = 10` |
| `long long n = 10LL;` | `var n = 10` (or `var n:i64 = 10`) |

A literal beside the text a converter reads, `1_000` and `i64("1_000")`,
is in [literals.md](literals.md).

Everything else about literals is C's:

- hex `0xff`, octal `017`, binary `0b101`, character constants `'a'`,
  and adjacent strings.
- An octal number is `0o17` too (#561), as `n.oct` writes one, so its
  text pastes back: `0o17` and `017` are the same 15.
  - It is `0o` or `0O` and digits of 0 to 7: `0o18` is an error.
- An `n` after an integer's digits makes a `BigInt` (#508), as in JS:
  `123n`, `0xffn`, `0o17n`, `0b101n`; see [bigint.md](bigint.md).
- **A `_` among the digits** is left out, as Swift and Perl have it
  (#671): `1_000_000` is 1000000, `0x7fff_ffff` 2147483647, and
  `0b1010_1010`, `0o7_7` and `1_000n` likewise.
  - It goes after a digit or another `_`, so `1__0` and `1_` are 10
    and 1, as Swift's are.
  - The digits after `0x`, `0o` or `0b` begin with a digit: `0x_ff` is
    an error that says where a `_` goes, and so is `0_x10`, whose `0x`
    is not written as it is.
  - A float's fraction and exponent are the same: `1_000.000_1`,
    `1e1_0`, `0x1_0.8p1`; `1e_5` is an error.
  - `0_10` is `010`, C's octal 8, as `010` is.
  - It is of literals alone: text read at run time is as before, so
    `i64("1_000")` is 1, as `strtol` reads it; a number's text never has
    one, so what `print` writes reads back.
  - An error of a literal quotes it as written: `1_000u` names
    `'1_000u'`.
- A literal inside an expression still has C's type, so a bare `1` is
  C's `int` (an `i32`).
- Where C would write `1UL << 40`, Kelvin writes `1:u64 << 40`.
- **A literal that does not fit the type it goes into** is an error
  (#663), where C only warned and changed its value: in a declaration,
  an assignment, an argument, a return and a literal's member or
  element.
  - `let c:u8 = 300` is `300 does not fit u8, whose values are 0 to
    255`, and so is `let u:u32 = -1` of its range.
  - A float with a fraction where an integer goes, `let x:i64 = 1.5`,
    says it has a fraction; `2.0` and `1e3` fit, as integers.
  - A declaration with no type is an `i64`'s, so `let x =
    18446744073709551615` does not fit (#678), where it was -1: write
    `let x:u64 = ...`.
- **A literal past u64's greatest**, which no integer type holds, is an
  error (#678), where C said `integer literal is too large to be
  represented in any integer type`: `99999999999999999999` and
  `0x1_0000_0000_0000_0000` say they are too large, and that a `BigInt`
  is written `99999999999999999999n`.
  - `BigInt(123456789012345678901234567890)` is the error too: its
    literal is `123456789012345678901234567890n`.

### Conversions (no C casts)

These serve every number, floats and `bool` included.

C's `(T)v` does not exist in Kelvin. There are two ways to convert:

- **`T(v)`**, a converter, for built-in types: `i32(x)`, `u8(c)`,
  `f64(n) / 2`, `bool(flags & 4)`. It is never C's
  cast (#513): it gives the nearest value `T` holds.
  - An integer past `T`'s range is `T`'s limit: `u8(300)` is 255,
    `i8(-200)` -128, `u64(-1)` 0.
  - A floating number is truncated toward zero, `i32(3.9)` is 3, and
    past `T`'s range is its limit, `i64(1e30)` is i64's largest; NaN is
    0.
  - A narrower float past its range is an infinity, `f32(1e300)`.
  - Of text, it reads the number (#36, below), clamped the same way.
  - Of a struct, it is the struct's attribute of that name (#512):
    `i64(1n << 1024)` of a BigInt is i64's largest.
  - Of a pointer that is no text it is an error: an address is `p.addr`.
  - At the top level it stays C's constant: `let small:u8 = u8(300)`.
- **`v:T`**, a type annotation, means exactly `v as T`: `0xdead:u16`,
  `1:u64 << 40`, `n:size_t`.
  - In the middle of a ternary (`c ? a : b`) and in a `case` label, a
    bare name after `:` is the separator, so annotate with a typedef
    there by using parentheses or `as`.
    - A type's word there is the separator too where a `(`, a `<` or
      a `.` follows it, which makes the other arm's value: `c ? x :
      u8(y)`, `c ? x : i64.max`, `c ? -f64.infinity : f64.infinity`
      (#35, #116, #578).
    - Else it annotates: `c ? 1:i8 : 2:i8`.
- **`v as T`**, for any type, including pointers and C typedef names:
  `malloc(n) as i32^`, `p as any^`, `n as size_t`. It is C's
  conversion, which wraps: `300 as u8` is 44, the way to the low bits.

#### Numbers from text

A converter reads a number from text (#36): `i64("42")`, `f64("1.5")`,
and with a base from 2 to 36 for an integer type, `i32("755", 8)`.

- The property form is the same converter: `"42".i64` is `i64("42")`,
  and `n.u8` is `u8(n)` for a number.
- Text is a string, `cstr`, `u8^`, `i8^`, an array of `u8` or `i8`, the
  text of a property such as `n.hex`, C's `char *`, or a `String` or a
  `Bytes` in a variable, read through its text (#88), as `i64(line)` of
  a line an IO gives.
  - One by reference too, `i64(&s)` or a `String^` parameter `i64(r)`,
    read through the text it refers to (#495), where the pointer was
    converted, an address.
  - `bool(&s)` is the pointer's, as it was.
- Every other value converts as before.
- Where kelvinc cannot see the type, C's `_Generic` makes the choice.

The text is read as C's `strtol` and `strtod` read it *(provisional
P47)*:

| Kelvin | Value | Why |
|--------|-------|-----|
| `i64("  +12")` | 12 | leading spaces and a sign |
| `i64("42abc")` | 42 | the longest number is taken |
| `i64("abc")`, `i64("")` | 0 | no number |
| `i64("0755")` | 755 | base 10 unless one is given |
| `i64("ff", 16)`, `i64("0xff", 16)` | 255 | |
| `i64(n.oct, 8)`, `i64(n.bin, 2)` | `n` | Kelvin's `0o` and `0b` too |
| `i8("300")`, `u8("-1")` | 127, 0 | clamped to the type's limits, with `errno` set to `ERANGE` |
| `f64("0x1.8p1")` | 3.0 | `strtod`'s hex floats, so `f64(x.hex)` is `x` |

- Every integer type reads text, `i128` and `u128` too.
- `bool` reads none: `bool(p)` of a pointer tells it from `nowhere`, as
  in C, and of a string, which is never `nowhere`, it is an error.
- A base is for text only: after a number it is an error, from kelvinc
  where it sees the number and from C (naming `kv_base_needs_text`)
  where only `_Generic` does.
- A `?:` of texts is text (`i32(argc > 1 ? argv[1] : "8")`).
- Floats are `strtod`'s and `strtof`'s own: out of range is an
  infinity, `errno` is `ERANGE` also when the result is tiny, and the
  decimal point is the one of the C locale in use.
- As for `.size`, a field named like a type wins over the property
  where kelvinc cannot see that the value is no struct, so `o.via.i64`
  of a C struct is its field: there, `i64(v)` converts.
- `.i64` takes no base: write `i64(s, 16)`.

`as` binds like C's cast. It is tighter than every binary operator and
looser than prefix operators, and it chains left to right:

| Kelvin | Means | C |
|--------|-------|---|
| `-x as u8` | `(-x) as u8` | `(uint8_t)-x` |
| `a * b as i64` | `a * (b as i64)` | `a * (int64_t)b` |
| `x as i64 as i32` | `(x as i64) as i32` | `(int32_t)(int64_t)x` |
| `(p as u8^)[0]` | index the converted pointer | `((uint8_t *)p)[0]` |

- Parenthesize to index or dereference the result of `as`.
  `p as u8^[0]` would read `u8^[0]` as a type.
- Writing a C cast, whether `(i64)x`, `(u8^)p` or `(size_t)n`, is an
  error that suggests `v as T` or `T(v)`.
- `as` binds tighter than `*` too, so
  `malloc(n as size_t * sizeof(i32))` means
  `malloc((n as size_t) * sizeof(i32))`.
- C casts to typedef names are caught as well.
  - `(size_t)n` and `(FILE *)p` get the Kelvin hint.
  - `(size_t)-1`, `(size_t)(n + 1)` and `(int32_t)*p` get it too (#689):
    a name ending in `_t` in parentheses, before `(`, `*`, `&`, `-` or
    `~` on its line, is a C cast, where they reached the C compiler,
    which said "expected expression".
  - A C type of two words, `(unsigned long)d` and `(long long)d`, and
    a program's struct, union or enum alone in parentheses, `(P)(1.0)`,
    get it in kc as in kelvinc (#880).

### Shifts by their width

- **A shift by a constant count at or past the width** of what it
  shifts, or by a negative one, is an error (#665), where C only warned:
  `x << 64` of an `i64`, `x >> -1`, and `x <<= n` and `x >>= n` so.
  - The width is as C shifts it: a `u8`, an `i16` and the like are made
    an `i32` first, so `y << 9` of a `u8` is 512, and `y << 32` the
    error.
  - A bare literal is C's `int`, 32 bits: `1 << 63` says to write
    `1:i64 << 63`; where kelvinc reckons it an `i64`, as a method's
    receiver (#548), `(1 << 40).plus(1)`, its width is 64.
  - A count known only at run time is C's, as before.

### Division by zero

- **An integer divided by a constant 0** is an error (#662): `n / 0`,
  `n % 0`, `n /= 0` and `n %= 0` say `'/ 0' divides an integer by zero,
  which has no value: C leaves it undefined`, where C only warned.
  - A divisor known only at run time is C's, as before.
  - A float divided by zero is IEEE 754's infinity, `1.0 / 0.0` and
    `f / 0` of an `f64`, which `f64.infinity` is.

### Powers: `**` and `pow`

```swift
let kib:i64 = 2 ** 10                    // 1024, worked out by kelvinc

let main():int32 {
    let n:i64 = 3
    println(n ** 4, " ", -2 ** 2, " ", 2 ** 3 ** 2, " ", 0 ** 0)   // 81 -4 512 1
    println(n.pow(4), " ", 4.pow(13, 497), " ", 3.pow(-1, 7))      // 81 445 5
    var x:i64 = 5
    x **= 2                              // 25
    println(x, " ", kib)
    return 0
}
```

- **`b ** e`** of two integers is `b` to the power `e`, as Python's
  (#380); see [operators.md](operators.md) for where it binds.
  - It is of `b`'s type, promoted as C promotes a shift's left operand:
    a `u8` or an `i16` gives an `i32`, an `i64` an `i64`, whatever `e`
    is.
  - It wraps as `*` does, as so many multiplications would: `n ** 40`
    of an `i64` 3 is 3^40 mod 2^64, and `w ** 64` of a `u64` 2 is 0.
  - `0 ** 0` is 1.
- **A negative exponent** has no integer power, as a reciprocal is no
  integer.
  - Written so, `2 ** -1` is an error that says to raise a
    floating-point number, `2.0 ** -1`.
  - One known only at run time ends the program, as a division by 0
    does: `kelvin: '**' of integers takes an exponent of 0 or more`.
- **Two literals** are worked out by kelvinc, exactly, into one: so
  `2 ** 40` is 1099511627776, and a global's value may be one.
  - The power is an `i64`, as a literal is: `2 ** 63` is an error that
    says to write `2.0 ** 63`, or `u64(2) ** 63`, which wraps as a
    `u64`.
  - Otherwise a literal base is an `i64` too: `2 ** n` counts past
    `i32`.
- **Its type is seen**, so `let y = n ** 2` needs no written type,
  where `n * 2` does.
- **`b.pow(e)`** is `b ** e`.
- **`b.pow(e, m)`** is `b` to the `e`, mod `m`, as Python's
  `pow(b, e, m)`.
  - It never overflows: the runtime multiplies in 128 bits, so
    `2.pow(1000, m)` of any `m` is exact.
  - The result has `m`'s sign, as Python's `%` gives: `4.pow(13, 497)`
    is 445, and `4.pow(13, -497)` is -52.
  - A negative `e` takes the inverse of `b` mod `m`: `3.pow(-1, 7)` is
    5. Where `b` and `m` share a factor there is none, and the program
    ends.
  - `m` of 0 is an error, written so, and ends the program otherwise.
  - Its type is what C gives `b % m`; `b`, `e` and `m` are integers of
    64 bits or fewer.

### Magnitude: `.abs`

```swift
let main():int32 {
    let n:i64 = -3
    let a:i32 = 3
    let b:i32 = 10
    let least:i8 = -128
    println(n.abs, " ", (a - b).abs, " ", (-5).abs, " ", least.abs)   // 3 7 5 -128
    return 0
}
```

- **`x.abs`** of a signed integer, `i8` to `i128`, is its magnitude, of
  its own type (#381): an `i8`'s is an `i8`.
  - Of arithmetic it is of the type C gives it: `(a - b).abs` of two
    `i32`s is an `i32`, and `(-k).abs` of an `i8` an `i32`, as C
    promotes `-k`.
  - It is a property, with no parentheses, and needs no import.
- **A signed integer's least** has no magnitude its type holds, so it
  stays as it is, as two's complement negates it, wrapping as `-` and
  `**` do: `least.abs` of an `i8` -128 is -128.
- **An unsigned integer** has no `.abs`: it is never negative.
- A struct's field named `abs`, and an attribute of your own, win.

### Sign: `.sign`

- **`x.sign`** of a signed integer is -1, 0 or 1, of its own type, as
  Rust's `signum` (#382): `(-3).sign` is -1, and an `i8`'s is an `i8`.
  - So `x.abs * x.sign == x`, the least too.
  - Of arithmetic it is of the type C gives it, as `.abs` is:
    `(a - b).sign`.
  - It is a property, with no parentheses, and needs no import.
  - It is read, never set: `n.sign = 1` is an error. A floating-point
    number's is -1 or 1, an `i64`, by its sign bit, and may be set
    (#597): [floatingpoint.md](floatingpoint.md).
- **An unsigned integer** has no `.sign`, nor a complex number, which
  has no order.
- A struct's field named `sign`, and an attribute of your own, win.

### Limits: `T.min` and `T.max`

- **`T.min` and `T.max`** are the least and the greatest value an
  integer type holds (#545), as Swift's: `i8.min` is -128, `u8.max` 255,
  `i64.max` 9223372036854775807.
  - Of `i8` to `i128` and `u8` to `u128`, by either name of the type:
    `int64.max` is `i64.max`. An unsigned type's `min` is 0.
  - Each is a `T`: `u8.max.typename` is `u8`, and `let x = i32.max` an
    `i32`.
  - Each is a constant, C's limit of the type, which goes where one
    goes: a global's value, an array's count, a `static_assert`.
  - They need no import.
  - In parentheses it is a value, no C cast: `(i64.max - 1) / 2`.
  - It begins a statement too, a body's one expression (#549): `let
    top():i64 { i64.max }`, and `xs.map { i64.random(1...6) }`. C's
    declaration, `i64 x`, is still an error that names Kelvin's.
  - Arithmetic past a limit is C's: `i32.max + 1` overflows, as `x + 1`
    of an `i32` does.
- **A type attribute of your own** of the name wins: `static let
  u16.max:Self = 7`.
- **A float's** `f64.max` and `f64.min` are math's, the prelude's
  (#591), C's `DBL_MAX` and `DBL_MIN`: see [math.md](math.md).

### Random: `T.random()`

- **`T.random()`** is any value of an integer type, each as likely
  (#547), as Swift's `T.random(in:)`: `u8.random()` is 0 to 255, and
  `i64.random()` any `i64`.
  - Of `i8` to `i128` and `u8` to `u128`; the value is a `T`.
- **`T.random(r)`** is one of the values of a range, each as likely:
  `i64.random(1...6)` is a die's roll, `u8.random(0..<10)` a digit.
  - `r` is a `Range<T>` ([ranges.md](ranges.md)): a range written there
    is of `T`, and a variable's is of its own type, `Range<i64>` to
    `i64.random`.
  - `lo...` runs to the type's greatest: `u8.random(250...)`.
  - An integer of 128 bits has no Range, so its `random` takes none.
- **An empty range** has no value to give, and ends the program, said,
  as Swift's does: `i64.random(n..<n)`.
- **The bits are the system's**, with no seed: no run repeats another,
  and they are good for a key or a token.
  - It needs no import.
- A floating-point type's is in
  [floatingpoint.md](floatingpoint.md), and `bool.random()` in
  [bool.md](bool.md).

### Bits: `.bits`

```swift
let main():int32 {
    var x:u8 = 0b101
    x.bits[1].flip()                          // 0b111
    x.bits[7] = true                          // 0b10000111
    x.bits[0] &= false                        // 0b10000110
    let k:i32 = 6
    println(x, " ", x.bits[7], " ", k.bits[0], " ", 5.bits[2])   // 134 true false true
    var bs = x.bits                           // its 8 bools, an Array<bool>
    println(bs, " ", u8(bs), " ", u8([false, true]))   // [false, true, true, false, false, false, false, true] 134 2
    return 0
}
```

- **`x.bits[n]`** of an integer, `i8` to `u128`, is its bit `n`, a
  `bool`, 0 the lowest (#530); see [bits.md](bits.md).
  - It is set with `=`, `|=`, `&=` and `~=` (xor), and a `bool`:
    `x.bits[n] = !!k` of an integer 0 or 1; an integer is no bit.
  - A signed integer's highest bit is its sign: `n.bits[63] = false` of
    an `i64` -1 is the `i64`'s most.
  - It reads and sets the bit where it is: no Array is made.
- **`x.bits[n].flip()`** flips bit `n`, in the var that holds `x`, as a
  `bool`'s `b.flip()`: a `let` is an error, and so is a value an
  expression gives.
- **`n`** is 0 to the width less 1, 0 to 31 of an `i32`: a literal past
  it is an error, and a value past it ends the program, as an index
  past an Array's count does. It is an integer of 64 bits or fewer, or an enum's value,
  so the bits may have names.
- **`x.bits`** alone is its bits as bools, an `Array<bool>` of its
  width, place 0 first: 8 of a `u8`, 64 of an `i64`.
  - It is a copy, a new Array each time: `var bs = x.bits` owns it, and
    changing `bs` leaves `x`.
  - It is walked, counted and printed as any Array is:
    `for b in x.bits`, `x.bits.count`, `println(x.bits)`.
  - It is not set whole: `x.bits = bs` is an error that names
    `x.bits[n] = b` and `x = u8(bs)`.
  - Arithmetic has C's width: `(x + 1).bits` of a `u8` is 32 bools, as
    `x + 1` is C's `int`; a literal alone is an `i64`, 64.
- **`T(bools)`** of an integer type is the way back (#530): the bools
  are its bits, place 0 first, the bits past them 0, so `u8(x.bits)` is
  `x`.
  - It takes a `[bool]` written, `u8([false, true])`, a fixed array of
    bools, or an `Array<bool>`.
  - More bools than T's width end the program: `u8(bs)` of 9 bools.
  - A signed T's highest bit is its sign: `i8(n.bits)` is `n`.
- An enum's value has `.bits`, as an `i32`'s, C's int (#469):
  `LIMIT.bits[2]`; see [enums.md](enums.md).
- **A `BigInt`** has them too (#531), of any width: `b.bits[n]` past its
  top is its sign, setting one there grows it, and `BigInt(bools)` reads
  its last bool as the sign; see [bigint.md](bigint.md#bits-bits).
- A floating-point number has none, and is read as `.sign`,
  `.exponent` and `.significand`; a `bool` flips with `b.flip()`, see
  [bool.md](bool.md).
- **`x.bit(n)` and `x.flip(n)`**, #454's, are gone with #530: each is
  an error that names `x.bits[n]` or `x.bits[n].flip()`.

## Where it lives

The core. Integers are kelvinc's own, written as C's types, with nothing linked. Their text (`.cstr`, `.dec`, `.hex`), printing them, and reading them from text (`i64("42")`) are the prelude's, `libkelvin`, linked without an import.

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| signed integers | `.abs` | the magnitude, of its type; the least stays as it is (#381) |
| | `.sign` | -1, 0 or 1, of its type (#382) |
| integer types | `T.min`, `T.max` | the least and the greatest value of the type, a `T`, a constant (#545) |
| | `T.random()` | any value of the type, each as likely, by the system's random bits (#547) |
| | `T.random(r)` | one of the values of a `Range<T>`; an empty one ends the program (#547) |
| integers | `b ** e` | `b` to the power `e`, of `b`'s promoted type, wrapping; `e` never negative (#380) |
| | `.pow(e)` | `b ** e` (#380) |
| | `.pow(e, m)` | `b` to the `e`, mod `m`, Python's `pow(b, e, m)`, without overflow (#380) |
| | `.bits` | its width of bools, an `Array<bool>`, place 0 first, a copy (#530) |
| | `.bits[n]` | bit `n`, a `bool`, set with `=`, `\|=`, `&=` and `~=` (#530) |
| | `.bits[n].flip()` | bit `n` flipped, in the var that holds it (#530) |
| | `T(bools)` | the integer of a `[bool]`'s bools, place 0 first: `u8(x.bits)` is `x` (#530) |
| | `.size` | `sizeof`, a `size_t` |
| | `.align` | `alignof` of its type, a `size_t` (#395) |
| | `.type`, `.typename` | the type, where a type goes; its name as text |
| | `.cstr` | the text, as `print` shows it, in the block's buffer |
| | `.dec`, `.hex`, `.oct`, `.bin` | text in that base, signed ones with a sign, `0x`/`0o`/`0b` prefixed |
| any number | `.i8` ... `.u64`, `.f32`, `.f64`, `.bool` | a conversion, `i64(v)` written after the value |
| text | `.i64` and the others | read a number from text, `i64("42")`; `i64(text, 16)` in a base |
| | `i64(s)`, `i64(&s)` | of a String or a Bytes, by value or by reference, read from its text (#88, #495) |
| an `i64` | `.i` | a `ci64`, `ci64(0, n)`: a Gaussian integer of the prelude's math, as `3 - 4.i` ([complex.md](complex.md), #819) |
| an `i128` | `.i` | a `ci128`, `ci128(0, n)`, the same of two `i128`s ([complex.md](complex.md), #830) |

The details are in [properties.md](properties.md); conversions are
above, under [Conversions](#conversions-no-c-casts). A float's
properties are in [floatingpoint.md](floatingpoint.md#properties-and-methods),
and `bool`'s in [bool.md](bool.md#properties-and-methods).

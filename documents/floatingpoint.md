# Floating point: `f32`, `f64` and `f128`

A number with a fraction: C's `float` and `double`, named by their size, and `f128`, IEEE 754's quadruple precision, Kelvin's own, the same bits on every platform. C's `long double` is `clongdouble`, for C's interfaces alone: use `f128`.

## Synopsis

<!-- fragment -->
```swift
let d = 1.5                         // an f64, inferred
var f:float32 = 1.5                     // no 1.5f: the type is on the declaration
let half = float64(n) / 2               // a converter
let x = float64("0x1.8p1")              // read from text: 3.0
println(0.1, " ", $[1.0, 0.5])      // 0.10000000000000001 [1.0, 0.5]
println(1.5.hex, " ", 3.9.int32)      // +0x1.8p0 3
println(f64.pi, " ", f64.infinity, " ", f64.ulpOfOne)   // 3.1415926535897931 inf 2.2204460492503131e-16
println(1.5.sign, " ", 1.5.exponent, " ", 1.5.significand, " ", f64(1, -1, 3))   // 1 -1 3 1.5: sign * significand * 2 ** exponent
println(f64.random(), " ", f64.random(-1.0, 1.0))       // from 0.0 up to 1.0, and from -1.0 up to 1.0
```

```swift
var x:f128 = 0.1                            // the nearest f128 to a tenth: a literal where an f128 goes is one
println(x)                                  // 0.100000000000000000000000000000000005
var d:f64 = 0.1
println(f128(d), " ", x == f128("0.1"))     // 0.100000000000000005551115123125782702 true: the f64's tenth, and the text's
println(f128(3), " ", f128("1e40"), " ", f128("0x1.8p1"))   // 3.0 1e+40 3.0
println(x + f128("0.2"), " ", x * 3)        // 0.300000000000000000000000000000000039, twice
println(f128(1) / 3, " ", f128(2).sqrt())   // 0.333333333333333333333333333333333317 1.41421356237309504880168872420969798
println(x.f64, " ", f128("-2.9").i64, " ", x < 1)           // 0.10000000000000001 -2 true
println(f128.infinity, " ", f128.nan == f128.nan)           // inf false
println(f128.pi, " ", f128.pi.hex)          // 3.1415926535897932384626433832795028 +0x1.921fb54442d18469898cc51701b8p+1
println(x.sign, " ", x.exponent, " ", x.significand)        // 1 -115 4153837486827862102824397063376077
println(exp(f128(1)) == f128.e, " ", sin(f128.pi))          // true 8.67181013012378102479704402604335225e-35: no import
```

## Description

Kelvin's floats are C's `float` and `double`, named by their size, and
`f128`, IEEE 754's binary128, which Kelvin reckons itself. This
document has the types, their literals, how they convert, read from
text, print and show as text; then `f128` on its own, and why
`clongdouble` is for C's interfaces alone. Integers are in
[integers.md](integers.md) and `bool` in [bool.md](bool.md).

| Kelvin | C | Significand | The same everywhere |
|--------|---|---|---|
| `f32` `float32` | `float` | 24 bits | yes |
| `f64` `float64` | `double` | 53 bits | yes |
| `f128` `float128` | none: Kelvin's own (#811) | 113 bits | yes |
| `clongdouble` | `long double` (#810) | 53, 64 or 113 bits, by platform | no |

- **The types:** `f32` and `f64`, also by their full names `float32`
  and `float64` (#151), the same type by another name, `var x:float64`,
  `float32(n)`, `float64.pi`.
  - C's `float` and `double` are errors that suggest the Kelvin name.
  - `f128`, also `float128`, is IEEE 754's binary128, the prelude's
    (#811), with no import: [below](#f128-ieee-754s-binary128).
  - C's `long double` is `clongdouble` (#810), of the platform's size,
    for C's interfaces: [below](#cs-long-double-clongdouble). Where
    you want more than an `f64`, write `f128`:
    [why](#f128-or-clongdouble-use-f128).
  - C99's `_Complex` is left out on purpose (#404); Kelvin's own
    complex numbers, `cf32`, `cf64` and `cf128`, are in
    [complex.md](complex.md), with the functions of the mathematics as
    functions and methods, `x.sin()`, and the constants as attributes
    of the type, `f64.pi` (#148).
- **Literals** are C's: `1.5`, exponents `1e9`, and hex floats `0x1p4`.
  - A `_` among the digits is left out (#671), as an integer's is:
    `1_000.000_1`, `1e1_0`; see [integers.md](integers.md#literals).
  - C's suffixes `f` and `L` (`1.5f`, `1.5L`) are errors. The type
    belongs on the declaration, or on the value as an annotation:
    `var f:f32 = 1.5`, `1.5:f32`.
  - Where an `f128` goes it is an f128, exact to 113 bits (#813):
    [below](#f128-ieee-754s-binary128).
  - A floating literal is an `f64`: `let d = 1.5`, `let e = 1e9`; see
    [grammar.md](grammar.md).
  - **`nan` and `inf`** are literals of `f64` too (#261), in any case,
    `inf` also `infinity`: `$/nan/i` and `$/inf(inity)?/i`. So what
    `print` shows of a NaN or an infinity, `nan`, `-inf`, reads back.
    - `nan:f32` converts one, as `(0.0 / 0.0) as f32` does.
    - A name the program declares is its own, `var inf = 2`; `nan(...)`
      is C's function; `Self.infinity` a member.

| C | Kelvin |
|---|--------|
| `float f = 1.5f;` | `var f:f32 = 1.5` |
| `long double q = 0.1L;` | `var q:f128 = 0.1`: the same 113 bits everywhere |

- **Converting:** `f64(n)` and the property form `n.f64` are
  converters (#513), the nearest value: `i32(3.9)` and `3.9.i32` are 3,
  `i64(1e30)` i64's largest, `i32(NaN)` 0, `f32(1e300)` an infinity;
  `n as f64` and `n:f64` are C's conversion. The rules are in
  [integers.md](integers.md#conversions-no-c-casts).
- **From text**, a converter reads the number as C's `strtod` and
  `strtof` read it (#36): `f64("1.5")`, `"1.5".f64`, and hex floats,
  `f64("0x1.8p1")` is 3.0, so `f64(x.hex)` is `x`.
  - Out of range is an infinity, and `errno` is `ERANGE` also when the
    result is tiny.
  - The decimal point is the one of the C locale in use.
  - A base is for integer types only. The table of what is read is in
    [integers.md](integers.md#numbers-from-text).
- **Printing:** `print` shows every digit the type holds, as `%.17g`
  does for an `f64` and `%.9g` for an `f32`, always with a `.` or an
  exponent (#259): what the value is, `0.1` being
  `0.10000000000000001`, `+0x1.999999999999ap-4`.
  - Trailing zeros go: `1.0`, `2.5`, not `2.5000000000000000`.
  - As in Swift, it is plain from 0.0001 up to 2^53 (2^24 for `f32`),
    where every integer is exact (`10.0`, `9007199254740992.0`), and
    has an exponent otherwise (`1e+16`, `1.0000000000000001e-05`).
  - The point is `.` whatever the C locale's, which `printf` would
    follow. See [printing.md](printing.md).
- **Text** is what `print` shows (#258, #259): every digit, with a
  point, `0.10000000000000001`, `1.0`, so that it pastes back into
  Kelvin as the value.
  - `.cstr`, `${x}` and `print` agree, and so does a float inside a
    value: a struct's member, an Array's element, an Optional's value.
  - `.dec` is the same text with a sign, `+0.10000000000000001`, `+2.0`,
    `-0.0`, and `.hex` C's `%a` with a sign, `+0x1.8p0`.
    - Each pastes back as the float: `+2.0` keeps its point (#558).
    - `.hex`'s exponent has its sign too, `+0x1.8p+1` and
      `-0x1.8p-2`, but an exponent of 0, which has none: `+0x1p0`,
      where C's `%a` writes `p+0` (#603). Both read back.
    - The text is Kelvin's own, on every system (#607), where it was
      the C library's `%a`: a subnormal is written as any other
      number, by its first 1, `5e-324.hex` is `+0x1p-1074`, as a
      `BigFloat`'s is. glibc's `%a` writes it
      `0x0.0000000000001p-1022`, which is read still.
    - A NaN has no sign: `nan`.
  - `.oct` and `.bin` of a float are errors.
  - A float inside a value shows as alone, `[11.0]`, `{x: 1.0}`,
    `some(1.0)` (#258). See [properties.md](properties.md).
- **Arithmetic** is C's, with C's promotions: an `f32` and an `f64` make
  an `f64`.
  - kelvinc compiles with `-ffp-contract=off`, so clang computes
    `a * b + c` with two roundings, as gcc does, and the results are
    the same with both.
- **`x.abs`** is the magnitude, of its type, C's `fabs` or `fabsf`
  (#381), with no import: `(-2.5).abs` is 2.5, and `(-0.0).abs` 0.0.
  - `x.abs()`, math's method, is the same.
- **`x.sign`** is -1 or 1, an `i64`, by its sign bit (#597), with no
  import: -1 for negative, 1 for positive.
  - It is the bit, so a zero and a NaN have theirs: `0.0.sign` is 1
    and `(-0.0).sign` -1.
    - An integer's is -1, 0 or 1, as it has one zero.
  - So `x.abs * x.sign as f64 == x` of any number but a NaN.
  - Called, `x.sign()`, it is an error that says to read it as
    `.sign`, with no parentheses, as of each attribute of a number but
    `x.abs()`, a method (#850), and of `.hex`, `.dec`, `.cstr` and
    `.typename` (#853).
  - **`x.sign = s`** sets the bit, in the var that holds `x`:
    `x.sign = -1` makes it negative, zeros and NaN too.
    - `x.sign *= -1` flips it, and `x.sign = y.sign` is C's
      `copysign`.
    - It is set with -1 or 1: another integer written out is an error,
      a `bool` too, and one worked out ends the program, `kelvin:
      '.sign' of an f64 is -1 or 1, and this set is neither`.
  - It was a `bool?`, `none` of NaN (#383).
  - A rational and a `BigFloat` have it too, -1 or 1
    ([rational.md](rational.md), [bigfloat.md](bigfloat.md)).
- **`x.exponent`** and **`x.significand`** are the two integers `x` is
  with its sign (#598), `i64`s, with no import: `x` is `x.sign *
  x.significand * 2 ** x.exponent`.
  - The significand is odd, so a number has one form: `1.0` is 1 times
    `2^0`, `1.5` is 3 times `2^-1`, and `8.0` 1 times `2^3`.
    - `1.0.exponent` is 0, `1.5.exponent` -1, and `3.0.exponent` 0, as
      3 is odd: it is not the exponent of the leading bit.
    - A zero's are 0 and 0.
  - A `BigFloat` is the same three, its mantissa and its exponent
    ([bigfloat.md](bigfloat.md)).
  - An infinity reads as 1 times `2^0` and a NaN as 0, as a `BigFloat`
    keeps them: `x.isInfinite` and `x.isNaN` tell them.
  - Of an `f64` the significand is below `2^53` and the exponent from
    -1074 to 1023; of an `f32`, below `2^24` and from -149 to 127.
  - **`x.exponent = e`** and **`x.significand = s`** set `x`, in the
    var that holds it, to the number of its sign and the other of the
    two: `x.exponent += 1` doubles it.
    - An exponent past the greatest makes an infinity, and one below
      the least a zero.
  - They were IEEE 754's raw fields, the exponent biased, `1.0`'s 1023
    (#383).
- **`f64(sign, exponent, significand)`** makes the number of the three
  (#598), integers all: `f64(1, -1, 3)` is 1.5, and `f32(1, -1, 3)` an
  `f32`.
  - `f64(x.sign, x.exponent, x.significand)` is `x`, of any finite `x`,
    a negative zero and a subnormal too.
  - The significand need not be odd: `f64(1, 0, 6)` is 6.0. A negative
    one's sign is taken with the sign's, and a zero has the sign's,
    `f64(-1, 0, 0)` is -0.0.
  - It is the nearest number, a tie to the even one, rounded once:
    `f64(1, 0, 9007199254740993)` is 9007199254740992.0.
    - Past the greatest it is an infinity, and below the least a zero.
  - A sign that is neither -1 nor 1 makes a NaN.
  - An infinity and a NaN are `f64.infinity` and `f64.nan`.
  - `BigFloat`, `BigRat` and `rat64` are made so too
    ([bigfloat.md](bigfloat.md), [rational.md](rational.md)).
- **The others are read**: `x.abs = y`, `x.isNaN = b` and the like are
  errors that say they are worked out of the value.
- **`x.isNaN`** is whether it is NaN, a `bool` (#382), with no import:
  `(0.0 / 0.0).isNaN` is true; an integer has none.
  - `<math>`'s `x.isnan` is the same.
- **`x.isInfinite`** is whether it is `inf` or `-inf`, and
  **`x.isFinite`** whether it is neither infinite nor NaN, `bool`s, as
  Swift's (#384), with no import: `(1e308 * 10.0).isInfinite` is true.
  - `<math>`'s `x.isinf` and `x.isfinite` are the same.
- **`x ** y`** is C's `pow`, where either is a floating-point number
  (#380), with no import: `2.0 ** 0.5` is 1.4142135623730951, and
  `2.0 ** -1` 0.5.
  - The operands convert as `*` converts them: an `f64` where either is
    one, or a floating-point literal, so `powf` only where each is an
    `f32` or an integer, `f ** 3` of an `f32` an `f32`.
  - It binds tighter than a prefix on its left and groups right to
    left, as Python's: `-x ** 2` is `-(x ** 2)`. See
    [operators.md](operators.md).
  - Two literals are worked out by kelvinc, with C's `pow`, so a
    global's value may be one, `let root2:f64 = 2.0 ** 0.5`.
  - `x **= y` is `x = x ** y`.
  - Of complex numbers it is their own ([complex.md](complex.md)).
- **The constants of the type** (#546) are Swift's `FloatingPoint`'s,
  attributes of `f64` and of `f32`, with no import:
  - `f64.nan` and `f64.signalingNaN`, a quiet NaN and a signaling one;
    `f64.infinity`.
  - `f64.zero`, 0.0 (#596): with `.infinity` and `.nan`, the three that
    every number of the family has, a rational's and a `BigFloat`'s
    too ([rational.md](rational.md), [bigfloat.md](bigfloat.md)).
  - `f64.greatestFiniteMagnitude`, the greatest finite number, C's
    `DBL_MAX`.
  - `f64.leastNormalMagnitude`, the least normal number above 0, C's
    `DBL_MIN`, and `f64.leastNonzeroMagnitude`, the least above 0, a
    subnormal, `0x1p-1074`.
  - `f64.ulpOfOne`, the gap from 1.0 to the next number, C's
    `DBL_EPSILON`.
  - `f64.pi`; an `f32`'s is the `f32` nearest it, 3.14159274, where
    Swift's is the one below.
  - `f64.radix` is 2, an `i64`.
  - Each but `radix` is of its type, `f32.ulpOfOne` an `f32`, and each
    is a constant, which goes where one goes: a global's value, a
    `static_assert`.
  - A type attribute of your own of the name wins. math, the
    prelude's (#591), has the rest, by C's names: `f64.tau`, `f64.e`, `f64.epsilon`, `f64.max`
    and `f64.min` ([math.md](math.md)).
  - An integer type's `T.min` and `T.max` are in
    [integers.md](integers.md).
- **`T.random()`** is a number from 0.0 up to 1.0, without it (#547),
  as Swift's `T.random(in: 0..<1)`, of `f64` or of `f32`, with no
  import.
  - **`T.random(lim)`** is from 0.0 up to `lim`, and
    **`T.random(start, lim)`** from `start` up to `lim`, each without
    the limit: `f64.random(-1.0, 1.0)`.
  - The bounds are numbers, converted to the type: `f32.random(10)`.
  - An `f64`'s is one of 2^53 numbers evenly spaced, each as likely,
    and an `f32`'s one of 2^24, scaled to the bounds.
  - A start not below its limit, a NaN, or bounds too far apart to
    tell their distance, as the least and the greatest, has no number
    to give, and ends the program, said.
  - The bits are the system's, with no seed, as an integer type's
    are: [integers.md](integers.md).

### `f128`: IEEE 754's binary128

`f128` (#811) is a sign, 15 bits of exponent and 113 of significand,
about 34 digits, up to 1.19e4932. It is Kelvin's own, written in Kelvin
in integer arithmetic, so a program computes the same bits wherever it
runs. It has what an `f64` has, above, and what this section adds.

- **`f128`**, also by its full name `float128`, needs no import: a
  program that names either has it, as it has `BigInt`.
  - It is a plain value of 16 bytes, no owner: it is copied, kept in a
    struct, an array, an `Array<f128>`, a Dictionary's value and an
    Optional, and zero where no value is given.
  - C's own 128-bit float is not asked for: Apple's clang has none.
  - **`cf128`** (#832), a complex number of two f128s, comes with it:
    [complex.md](complex.md). `x.i` of an f128 is `cf128(0, x)`.
- **A literal where an f128 goes is an f128** (#813), exact to 113
  bits: `var x:f128 = 0.1` is the nearest f128 to a tenth, where an
  f64 first would be the f64's, wrong from the 17th digit.
  - A declaration, an assignment, `x = 0.3`, `xs[0] = 0.3`; an
    argument and a result, `half(0.1)`, `{ 0.1 }`; a member and an
    element, `{0.1, 2}`, `[0.1, 0.2]`; an arm of a choice beside an
    f128.
  - An argument beside an f128, of a function of many overloads
    (#824): `pow(x, 0.5)`, `atan2(1.0, x)`.
    - The literal is read by the functions of the name that have as
      many parameters as the call has arguments, and an f128 wherever
      the call gives one: where each takes an f128 there, it is one.
  - An operand beside an f128: `x + 0.1`, `0.1 < x`, `x *= 0.5`.
  - `f128(0.1)` itself, and `float128(0.1)`.
  - Every form of a number: `1e40`, `0x1.8p1`, `1_000.5`, an
    integer's, `inf` and `nan`, with a sign or none.
    - Past an `f64`'s range too: `1e4000` is no infinity.
  - Both compilers read the digits themselves, as `f128(text)` reads
    them, and write the bits.
  - Arithmetic of literals is no literal: `var x:f128 = 0.1 + 0.2` is
    an error, as C reckons it in `f64`s. Write `x = 0.1`, then `x +=
    0.2`.
  - A variable is no literal: `var x:f128 = d` of an `f64` is the
    f64's value, converted, below.
- **Made of a number,** exactly where the number fits 113 bits.
  - `f128(n)` of an integer of any type, `i8` to `u128`: exact up to
    113 bits, the nearest past them.
  - `f128(d)` of an `f64` or an `f32`: exact, as every one of them is
    an f128.
    - Of a variable it is the variable's value: of an `f64` that holds
      0.1, the f64's tenth, widened.
    - `f128(0.1:f64)` says the same of a literal.
- **`f128(text)`** reads one, all of the text, blanks at its ends
  aside, of a `cstr` or a String by reference, `f128(&s)`.
  - A decimal, with a point and an exponent or neither: `"0.1"`,
    `"-.5"`, `"1.5e-3"`.
  - A hex float, `"0x1.8p1"`; `inf`, `infinity` and `nan`, in any case.
  - The text is read exactly and rounded once: the nearest f128, a tie
    to the even one, the same on every platform, where `strtold` is
    the C library's.
    - Past the greatest it is an infinity; below half the least, about
      6.5e-4966, it is 0.
  - Text that is none is a NaN, as a `BigFloat`'s: `f128("x")`,
    `f128("1.5x")`, `f128("")`.
- **To a number:** `f64(x)` and `x.f64`, and so `f32`, and the integers
  `i8` to `u128`, and `x.bool`, C's truth.
  - An `f64` and an `f32` are the nearest, rounded once.
  - An integer is toward zero, and its type's limit past its range, as
    every converter gives (#513); 0 of a NaN.
- **Where a type is written** (#844), an f128 takes any number and goes
  where any number goes, as an `f64` does, converted as C converts an
  `int` where a `double` goes: `f128(n)`, `x.f64`, `x.i32`, the
  nearest.
  - A declaration and an assignment, `var w:f128 = n`, `var d:f64 =
    x`; an argument, `half(n)`; a result, `return n`, `{ x }`; a member
    and an element, `{n, d}`, `[n, d]`, `xs[0] = n`; a Dictionary's
    value and an Optional's; a choice's arm, `c ? x : n`.
  - A choice of number literals, `c ? 3 : 4.5`, each arm read as an
    f128 (#877).
  - `x as T` and `x:T`, `n as f128`, `x as i32`, `1.5:f128`.
  - A function that takes an f128 takes a number where none of its
    overloads takes it as it is: `sin(n)` of an `i32` is still the
    f64's, and `pow(x, d)` of an f128 and an `f64` is `pow(x,
    f128(d))`.
  - Arithmetic of one type, `d * 2`, is converted too; of literals
    alone, `0.1 + 0.2`, it stays an error (#813).
  - A `bool` is 1.0 or 0.0, `f128(b)`: a variable, and `true`, `a <
    b`, `!b` and `a && b` (#846).
  - A `clongdouble` is not converted: `var q:clongdouble = x` is an
    error that says to write `clongdouble(x)`; `x as clongdouble` and
    `q as f128` convert, written.
- **Arithmetic** (#812): `+ - * /`, `+=` and its kin, and the square
  root, `x.sqrt()` and `sqrt(x)`.
  - Each result is the nearest f128 to what it is exactly, a tie to the
    even one, as IEEE 754 has it.
    - A quotient is two steps of 58 and 57 bits, and a square root is
      reckoned in 128-bit integers (#826): some 150 and 190
      nanoseconds.
  - Past the greatest it is an infinity, and below the least normal a
    subnormal, at last 0.
  - A NaN where there is no number: `0 / 0`, an infinity less itself,
    an infinity times 0, the root of a negative number.
    - `x / 0` is an infinity, and no division by zero.
  - `-x` is `x` of the other sign.
  - `x % y` (#823) is C's `fmod`, exact: what is left of `x` when `y`
    is taken from it a whole number of times, toward zero.
    - It has `x`'s sign and is less than `y` in magnitude: `f128(7) %
      2` is 1.0, and `f128(-7) % 3` -1.0.
    - Exact however far apart the two are: `x % 0.1` of an f128
      `1e30` is `0.0999518517513903191036736005514353816`.
    - A NaN of an infinity and by 0; by an infinity it is `x` itself.
- **Compared:** `== != < <= > >=`.
  - A NaN equals nothing, itself included, and has no order.
  - `-0.0` equals `0.0`.
- **With another number** on either side, of arithmetic and of a
  comparison: an integer of any size, an `f32` or an `f64`, which is
  made an f128 first, `f128(n)`, as C makes an `int` a `double` beside
  one: `x + 1`, `1 / x`, `x * d`, `x < n` (#843).
  - Exactly where it fits 113 bits, as an `f64` and every integer to
    an `i64` do; an `i128` or a `u128` past them is the nearest.
  - A literal there is an f128 (#813): `x + 0.1` adds the f128's
    tenth, and `x + d` of an `f64` the variable's.
  - A `cf128` takes them so too, `z * n`.
  - A `clongdouble` does not mix with it: `x + q` is an error that
    says to convert it, `f128(q)` ([why](#f128-or-clongdouble-use-f128)).
- **Its text** is an `f64`'s way with 36 digits (#258, #259): every
  digit it takes to read it back, a point always, `1.0`.
  - `println(x)`, a template's `${x}`, `x.string` and `String(x)`
    (#844), a String, and `x.cstr`.
  - `"1.5".f128` and `s.f128` of text read it, `f128(text)` (#844).
  - The zeros at the end are left out: `f128(1.5)` is `1.5`.
  - An exponent where it is past 2 to the 113 or below 0.0001:
    `1e+40`.
  - `inf`, `-inf`, `nan`.
  - So `f128(text)` of what `print` shows gives the number back, on
    any platform.
  - `x.dec` is its text with a sign always, `+2.0`, and `x.hex` its
    hex float, `+0x1.8p+1`, as an `f64`'s (#603, #607), each a String:
    a subnormal by its first 1 too, `+0x1p-16494`; `f128(x.hex)` is
    `x`.
- **The type's constants** (#814) are an `f64`'s, each the nearest
  f128.
  - `f128.pi`, and the mathematics': `.tau`, `.e`, `.ln2`, `.ln10`,
    `.log2e`, `.log10e`, `.sqrt2`.
  - Its limits: `.greatestFiniteMagnitude`, about 1.19e4932, also
    `.max`; `.leastNormalMagnitude`, about 3.36e-4932, also `.min`;
    `.leastNonzeroMagnitude`, about 6.5e-4966.
  - `.ulpOfOne`, the gap at 1.0, 2 to the -112, also `.epsilon`;
    `.radix`, 2, an `i64`; `.signalingNaN`, with `.zero`, `.infinity`
    and `.nan`.
- **`x.sign`, `x.exponent` and `x.significand`** are an `f64`'s
  (#597, #598), read and set (#825), and so is
  `f128(sign, exponent, significand)`: `f128(1, -1, 3)` is 1.5.
  - The significand is odd, below 2 to the 113, so an `i128`; the
    exponent an `i64`, from -16494 to 16383.
  - `x.sign = 2`, a number written out that is neither -1 nor 1, is
    an error before the program is built, as an `f64`'s (#885); one
    worked out ends the program, `kelvin: '.sign' of an f128 is -1 or
    1, and this set is neither`.
- **The whole numbers about it:** `x.floor()`, down; `x.ceil()`, up;
  `x.trunc()`, toward zero; `x.round()`, the nearest, a half away from
  zero, as C's.
  - Each is an f128; a result of 0 keeps `x`'s sign, `-0.0`.
- **`f128.random()`** is from 0.0 up to 1.0, without it, by 113 of the
  system's random bits (#547), and `f128.random(lim)` and
  `f128.random(start, lim)` as an `f64`'s.
- **The functions of the mathematics** (#815, #835, #836, #839), each
  as a function and as a method, with no import: `exp(x)`, `x.exp()`.
  - `exp`, `exp2`, `log`; `sin`, `cos`, `tan`, `asin`, `acos`, `atan`;
    `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh`; `pow(x, y)` and
    `atan2(y, x)`, of two f128s; `cbrt`, `log2`, `log10`, `expm1`,
    `log1p` and `hypot(x, y)`; `erf` and `erfc` (#840); `lgamma` and
    `tgamma` (#841).
  - Each is reckoned in a working number of 256 bits, the module's
    own: a sign, four words and an exponent, a plain value with no
    heap. Its sum, product, quotient and square root are cut to 256
    bits, a function comes to 250 bits and more, and is rounded once.
    - So a result is the nearest f128 to what it is exactly, but where
      that lies within 2 to the -120 of the middle of two f128s, where
      it is one of the two.
    - Where C's `sinl` of a `clongdouble` is what the platform's
      library makes it, within some units of the last bit.
  - An angle of any size is brought within a quarter turn by the bits
    of 2 / pi, 16896 of them, a table of the module's (#836).
    - `sin(f128.pi)` is what pi is past the f128 nearest it,
      `8.67181013012378102479704402604335225e-35`, and
      `sin(f128("1e4900"))` is the nearest f128 too.
  - The same on every platform, reckoned in integers; and slower than
    an `f64`'s by far, some 2 to 4 microseconds a call; `lgamma` and
    `tgamma` to 12, and `erfc` by 2.5 to 80, below.
  - `exp(f128(1))` is `f128.e`, `log(f128(2))` is `f128.ln2`, and
    `atan(f128(1)) * 4` is `f128.pi`, to the last bit.
  - A NaN where there is no number, `log(-1)`, `asin(2)`; `log(0)` is
    `-inf`; past the range an infinity or 0.
  - Of a zero, the functions that give 0 give that zero, its sign
    kept: `sin(-0.0)` is `-0.0`.
  - `atan2(y, x)` is the angle of the point, from -pi to pi, with
    `y`'s sign: `atan2(-1, -inf)` is -pi. Of a `y` that is 0 it is
    that zero right of 0, and pi with `y`'s sign left of it, an `x` of
    `-0.0` too, as C's (#885): `atan2(-0.0, -1)` is -pi.
  - `cbrt` of a cube, `log2` of a power of 2 and `log10` of a power of
    10 are whole (#823).
  - `expm1(x)` and `log1p(x)` are right where `x` is small, where
    `exp(x) - 1` and `log(1 + x)` lose most of their digits; so are
    `sinh`, `tanh`, `asinh` and `atanh`.
  - `hypot(x, y)` does not overflow where `x * x` would, and is the
    nearest always, the sum of the squares reckoned whole.
  - `exp2(x)` of a whole `x` is 2 to it exactly, and below the least
    a zero: `exp2(f128(-16494))` is the least, and `-16495` 0.0.
  - `erfc(x)` keeps every bit far out, where `1 - erf(x)` keeps none:
    `erfc(10)` is `2.08848758376254475700078629495778865e-45`, and
    past some 106.6 it is 0.0. Below 2.5 the two are of a series whose
    terms are all above 0, some 6.5 microseconds a call; past it of
    Laplace's continued fraction, whose levels are the more the nearer
    to 2.5: some 80 microseconds by 2.5, 40 by 5, 12 by 20.
  - `lgamma(x)` is the log of the gamma function's magnitude, as C's,
    and `tgamma(x)` the function (#841): `tgamma(0.5)` squared is
    `f128.pi`, and `tgamma(31)` is 30! exactly.
    - Of Stirling's series from 64, below it of the number moved up and
      the product of what it moved by, by 1 and by 2, where `lgamma`
      is 0, of a series of zeta(k), and below 0 of Euler's
      reflection, so that every bit is kept by 1, by 2 and by a whole
      number below 0.
    - By a zero of `lgamma` below -2, as by -2.457, its two parts all
      but cancel, and the working number keeps some 21 bits past the
      result's last: there a result is the nearest but within 2 to the
      -21 of the middle of two. Each of the seven f128s nearest each
      of the 78 zeros from -2 to -41, 523 with the whole numbers
      among them left out, was tried, every one the nearest.
    - `tgamma` past some 1755.5 is an infinity, and below some -1800
      a zero of its sign; of a whole number below 0 and of `-inf` a
      NaN, of `-0.0` `-inf`; `lgamma` of a zero, a whole number below
      0 and an infinity `inf`.
- **The rest of `math.h`'s** (#839), exact, each as a function and a
  method, as an `f64`'s:
  - `fma(x, y, z)`, `x * y + z` rounded once: `fma(a, b, -1)` of `1 +
    2^-112` and `1 - 2^-112` is `-2^-224`, where `a * b - 1` is 0.0.
  - `fmod(x, y)`, `x % y`; `fmin` and `fmax`, a NaN beside a number
    left out, as C's, and `-0.0` the lesser of two zeros; `copysign(x,
    y)`, `x`'s magnitude with `y`'s sign.
  - `floor(x)`, `ceil(x)`, `round(x)` and `trunc(x)`, as the methods
    are; `fabs(x)` and `abs(x)`, `x.abs`; and `x.abs()`, `x.abs`, as
    an `f64`'s method is (#848).
  - `x.isnan`, `x.isinf` and `x.isfinite`, math's names of the tests,
    and `x.bool`, C's truth: all but a zero, a NaN too.
  - `n.f128` of any number, `f128(n)`, as `n.f64` is `f64(n)`; and
    `x.f128` of an f128 is `x`.
  - `x ** y` (#823) is `pow(x, y)`, with an f128, an `i64`, a `u64` or
    an `f64` on either side, and `**=`.
    - To a whole `y` of 64 or less in magnitude it is the nearest f128
      always, reckoned whole: `x ** 2` is `x * x` and `x ** -1` is `1 /
      x`, to the last bit.
    - At a 0, an infinity and a NaN it is C's (#885): anything to the
      0 is 1, and 1 to anything, a NaN too; -1 to an infinity is 1; a 0
      and an infinity keep their sign to an odd `y`, `pow(-inf, 3)` is
      `-inf` and `pow(-0.0, 3)` `-0.0`.
    - A number below 0 to a `y` that is not whole is a NaN.
  - A literal beside an f128 is an f128: as a method's argument,
    `x.pow(0.5)`, and as a function's, `pow(x, 0.5)` (#824), though
    `pow` is many functions.
    - A variable there is converted, as anywhere (#844): `pow(x, d)`
      of an `f64` is `pow(x, f128(d))`.
  - `BigFloat(x)` is an f128 as a `BigFloat`, exactly, and `f128(b)`
    the nearest f128 to a `BigFloat`, with `#import <BigNum>`
    ([bigfloat.md](bigfloat.md)).
- **Its bits** are its two members, `x.hi` and `x.lo`, each a `u64`:
  the sign, the exponent and the top of the fraction in `hi`.
  - On a little-endian machine its 16 bytes are those of C's
    `_Float128`, where C has one.
  - A C function that takes a `_Float128` is not called with one: C
    passes the two otherwise.

### `f128` or `clongdouble`: use `f128`

Both may hold more than an `f64`. Only one says how much.

| | `f128` | `clongdouble` |
|---|---|---|
| Its significand | 113 bits, about 34 digits, on every platform | 53 bits on Apple's arm64, an `f64` and no more; 64 on x86, Intel Macs and Linux, in 16 bytes of which 10 hold it; 113 on arm64 Linux |
| Its range | up to 1.19e4932, everywhere | up to 1.8e308 on Apple's arm64, 1.19e4932 elsewhere |
| A tenth | `0.100000000000000000000000000000000005`, everywhere | `0.10000000000000001` on a Mac, other digits on Linux |
| `+ - * /` and the root | the nearest, IEEE 754's, Kelvin's own | C's: the hardware's, or the C library's in software |
| `exp`, `sin` and their kin | the nearest f128, with no import | C's `expl`, `sinl`, with `#import <math.h> as C`, as exact as the platform's library |
| Its text | 36 digits, read back the same on any platform | the platform's digits, read back where they were printed |
| Its constants, `.sign`, `.hex`, `x.sin()` | all of an `f64`'s | none |
| Speed | software: some 150 ns a division, 2 to 4 µs a function | x87's hardware on x86; software on arm64 Linux |

- **Avoid `clongdouble` at any cost.** Its name claims no size, as C's
  type has none.
  - The same program gives other numbers on a Mac and on Linux: a
    test that checks its digits passes on one and fails on the other.
  - On Apple's arm64 it is an `f64`: a program that chose it for
    precision has none more, and nothing says so.
  - Its text does not travel: what one platform prints, another
    reads as another number.
  - Its functions are the C library's, each as exact as that
    platform's library makes it, and each platform's its own.
  - Kelvin gives it nothing of its own: no constants, no `.sign`, no
    `.hex`, no methods, and an `f128` does not mix with it.
- **Use `f128`** wherever an `f64` is not enough. It is the same 113
  bits everywhere, its results are the nearest, its text reads back,
  and it has all that an `f64` has.
- **`clongdouble` is for C's interfaces alone**: the value a C
  function gives or takes, `strtold`, `sqrtl`, a member of a struct a
  header declares. Take it from C and convert it at once, `f128(q)`,
  which is exact on every platform (#843).

### C's long double: `clongdouble`

```swift
#import <stdlib.h> as C
#import <math.h> as C
let q:clongdouble = strtold("2.5", nowhere)             // C's long double, as the platform has it
println(sqrtl(q * 10), " ", q / 2, " ", f64(q) + 1)     // 5.0 1.25 3.5
```

- **`clongdouble`** is C's `long double` (#810), named as `cstr` is:
  C's type, not one of Kelvin's.
  - Its size is the platform's:
    - an `f64`'s 53 bits on Apple's arm64;
    - x87's 64 bits on x86 Linux and on Intel Macs;
    - 113 bits on arm64 Linux, in the C library's software.
  - So it is for C's interfaces: `strtold`, `sqrtl`, a member of a
    struct that a header declares.
    - A number that is the same everywhere is an `f64`, or an `f128`
      where an `f64` is not enough.
  - `long double` itself is an error that names it.
- **Its arithmetic is C's:** `+ - * /`, the comparisons, `+=` and its
  kin, and `**`, C's `powl`.
  - With an `f64`, an `f32` or an integer, the result is a
    `clongdouble`.
  - With an `f128` and a `cf128` it does not mix: `q + x` is an error
    that says to convert it (#843).
- **It converts** to and from every number of C's, and an `f128`.
  - `f128(q)` is exact, as every platform's 53, 64 or 113 bits fit, by
    C's `frexpl` (#843); `clongdouble(x)` and `x.clongdouble` of an
    `f128` are the nearest the platform holds, by C's `ldexpl`.
  - `clongdouble(x)` and `x as clongdouble` make one.
  - `f64(q)`, `f32(q)` and `i64(q)` give the nearest value the type
    holds, as every converter does.
  - Where one goes, a number is converted as C converts it:
    `var q:clongdouble = d`, `var d:f64 = q`.
  - A literal is an `f64` first, as C's `0.1` with no suffix is a
    double.
    - `clongdouble("0.1")` reads every digit the platform keeps, by
      C's `strtold`.
- **It prints** as an `f64` does, with the digits its size needs:
  `println(q)`, a template's `${q}`, `String(q)` and `q.cstr`.
  - So its text reads back, `clongdouble(text)`, on the platform that
    printed it.
- **What it has not** is what Kelvin's own floats have.
  - The type's constants, `f64.pi` and the rest, and `T.random()`.
  - `.abs`, `.sign`, `.exponent`, `.significand`, `.isNaN` and its
    kin, `.dec` and `.hex`, and the methods of the mathematics,
    `x.sin()`.
  - Convert it, `f64(q).hex`, or call C's function, `fabsl(q)`.
  - It is no key of a Dictionary or a Set, as no float is.

## Where it lives

The core. `f32` and `f64` are kelvinc's own, written as C's types, with nothing linked. Their text (`.cstr`, `.dec`, `.hex`), printing them, and reading them from text (`f64("1.5")`) are the prelude's, `libkelvin`, linked without an import.

`f128` is the prelude's: modules/f128.k, written in Kelvin alone, built by `kelvinc --prelude` into `f128.kh` and an object that libkelvin holds; a program that names `f128` or `float128` imports it as if it began with `#import <f128>`. Its text, read and written, is reckoned by the prelude's `BigInt`. Its functions are reckoned in the module's working number, `f128_w`, of 256 bits (#835, #836), the sines by a table of 2 / pi's bits, which tools/f128_two_over_pi.py writes, and a whole power and `hypot` in `BigInt`s. `BigFloat(x)` of an f128 and `f128(b)` are modules/BigNum.k's.

`clongdouble` is C's `long double`, and of Kelvin's it has its text and its reading alone, the prelude's `kv_cstr_f80`, `kv_string_f80` and `kv_text_f80`. Complex numbers are in [complex.md](complex.md).

## Properties and methods

| On | Property | Gives |
|---|---|---|
| `f32.`, `f64.`, `f128.` | `.nan`, `.signalingNaN`, `.infinity`, `.pi` | the type's constants, of the type, with no import (#546, #814) |
| | `.zero` | 0.0, of the type (#596) |
| | `.greatestFiniteMagnitude`, `.leastNormalMagnitude`, `.leastNonzeroMagnitude`, `.ulpOfOne` | its limits and the gap at 1.0, of the type (#546, #814) |
| | `.radix` | 2, an `i64` (#546) |
| | `T.random()` | a number from 0.0 up to 1.0, without it, by the system's random bits (#547) |
| | `T.random(lim)`, `T.random(start, lim)` | from 0.0, or from `start`, up to `lim`, without it (#547) |
| `f128.` | `.tau`, `.e`, `.ln2`, `.ln10`, `.log2e`, `.log10e`, `.sqrt2`, `.max`, `.min`, `.epsilon` | the constants of the mathematics and its limits by C's names, each the nearest f128, with no import (#814); an `f64`'s and an `f32`'s are math's ([math.md](math.md)) |
| | `f128(n)` | of an integer, `i8` to `u128`: exact up to 113 bits, the nearest past them (#811) |
| | `f128(d)` | of an `f64` or an `f32`, exactly |
| | `f128(text)` | of a `cstr` or a String by reference, read exactly and rounded once; a NaN of what is none |
| | `f128(sign, exponent, significand)` | the number of the three integers, the nearest; a NaN of a sign that is neither -1 nor 1 (#814) |
| a literal | `0.1`, `1e40`, `0x1.8p1`, `3`, `inf`, `nan` where an f128 goes | the nearest f128, exact to 113 bits (#813) |
| `clongdouble` | `clongdouble(x)`, `clongdouble(text)` | C's `long double` of a number, or read from text by C's `strtold` (#810); of an `f128` the nearest (#843) |
| | `f128(q)` | the f128 of it, exactly (#843) |
| | `.size`, `.align`, `.type`, `.typename`, `.cstr` | as an `f64`'s, of C's `long double` (#810) |
| `f32`, `f64`, `f128` | `.size` | `sizeof`, a `size_t`: 16 of an `f128` |
| | `.align` | `alignof` of its type, a `size_t` (#395) |
| | `.type`, `.typename` | the type, where a type goes; its name as text |
| | `.cstr` | the text `print` shows, every digit with a point, `1.0`, `0.10000000000000001` (#258, #259), in the block's buffer; an `f128`'s 36 digits |
| | `.dec`, `.hex` | its text, `+2.0`, and its hex float, as C's `%a`, each with a sign; `.hex`'s exponent has its sign, but of 0, `+0x1p0` (#603), and a subnormal's is by its first 1, `+0x1p-1074` (#607) |
| | `x ** y`, `**=` | C's `pow` or `powf`, the operands converted as `*` converts them (#380); of an `f128` its `pow`, with an `f128`, an `i64`, a `u64` or an `f64` on either side, to a whole `y` of 64 or less the nearest always (#823, #835) |
| | `.abs` | the magnitude, `fabs` or `fabsf`, of its type (#381) |
| | `.sign` | -1 or 1, an `i64`, by its sign bit: a zero's and a NaN's too (#597) |
| | `.sign = s` | sets the sign bit, with -1 or 1 (#383, #597, #825) |
| | `.exponent`, `.exponent = e` | the power of 2 its significand is times, an `i64`, read and set (#598, #825) |
| | `.significand`, `.significand = s` | the odd integer it is times that power, 0 of a zero, an `i64`, an `i128` of an `f128`, read and set (#598, #825) |
| | `f64(sign, exponent, significand)`, `f32(...)` | `sign * significand * 2 ** exponent`, of three integers, the nearest; a NaN where the sign is neither -1 nor 1 (#598) |
| | `.isNaN` | whether it is NaN, a `bool` (#382) |
| | `.isInfinite`, `.isFinite` | whether it is `inf` or `-inf`; whether it is neither infinite nor NaN, `bool`s (#384) |
| | `.i8` ... `.u64`, `.f32`, `.f64`, `.f128`, `.bool` | a conversion, `i64(v)` written after the value; of an `f128`, `.i8` to `.u128` too; `.f128` of any number (#839) |
| `f128` | `.string`, `String(x)` | its text, a String, which print shows (#844) |
| | `x as T`, `x:T`, `T(x)` | a number of it and an f128 of a number, the nearest; and where a type is written, as an `f64` (#844) |
| | `+ - * /`, `+=` `-=` `*=` `/=` | the nearest f128, with an `f128` or any other number but a `clongdouble` on the other side, made an f128 first (#812, #843) |
| | `x % y`, `%=` | C's `fmod`, exact, of `x`'s sign, with an `f128` or any other number on the other side (#823, #843) |
| | `-x`, `== != < <= > >=` | the other sign; compared with an `f128` or any other number (#843) |
| | `.clongdouble`, `clongdouble(x)` | C's long double of it, the nearest the platform holds (#843) |
| | `.sqrt()`, `sqrt(x)` | the square root, the nearest; a NaN of a negative number (#812) |
| | `.floor()`, `.ceil()`, `.trunc()`, `.round()` | the whole number down, up, toward zero, and the nearest, a half away from zero (#814) |
| | `exp(x)`, `log(x)`, `sin(x)`, ..., `atanh(x)`; `x.exp()`, ... | the function, the nearest f128, in a working number of 256 bits, with no import (#815, #835, #836) |
| | `pow(x, y)`, `x.pow(y)`, `atan2(y, x)`, `y.atan2(x)` | the two-argument ones, of two f128s (#815, #835, #836) |
| | `cbrt(x)`, `log2(x)`, `log10(x)`, `expm1(x)`, `log1p(x)`, `hypot(x, y)`; `x.cbrt()`, ... | each the nearest f128 (#823, #835) |
| | `exp2(x)`, `x.exp2()` | 2 to the x, the nearest; of a whole `x` exact (#839) |
| | `erf(x)`, `erfc(x)`; `x.erf()`, `x.erfc()` | the error function and 1 less it, the nearest (#840) |
| | `lgamma(x)`, `tgamma(x)`; `x.lgamma()`, `x.tgamma()` | the log of the gamma function's magnitude, and the function, the nearest (#841) |
| | `fma(x, y, z)`, `fmod(x, y)`, `fmin`, `fmax`, `copysign`; `x.fma(y, z)`, ... | as C's, exact: `fma` rounded once (#839) |
| | `floor(x)`, `ceil(x)`, `round(x)`, `trunc(x)`, `fabs(x)`, `abs(x)` | the methods' and `.abs`, as functions (#839) |
| | `.abs()` | `.abs`, as an `f64`'s `x.abs()` is its method; another attribute called is an error, `x.sign()` (#848) |
| | `.isnan`, `.isinf`, `.isfinite`, `.bool` | math's tests, and C's truth, `bool`s (#839) |
| | `.f128` | itself; of any other number `f128(n)` (#839) |
| | `.hi`, `.lo` | its bits, two `u64`s |
| | `.i` | a `cf128`, `cf128(0, x)`: the value rotated a quarter turn ([complex.md](complex.md), #832) |
| | `BigFloat(x)`, `f128(b)` | with `#import <BigNum>`: an f128 as a `BigFloat`, exactly; the nearest f128 to a `BigFloat` (#815) |
| text | `.f64`, `.f32`, `.f128` | read a number from text, `f64("1.5")`; `"1.5".f128` is `f128("1.5")` (#844) |

The details are in [properties.md](properties.md).

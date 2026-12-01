# Math: `math.h` and complex numbers, of the prelude

The functions of C's `math.h` for `f64` and `f32`, their constants, and complex numbers `cf64` and `cf32`, and Gaussian integers, `ci64`, with no import. Of a number of any size they are `<BigNum>`'s: [bignum.md](bignum.md).

## Synopsis

```swift
let main():int32 {
    let i = cf64(0.0, 1.0)                        // or complexFloat64(0.0, 1.0), by the alias
    let z = cf64(1.0, 2.0)
    let w = exp(z) * z + 1.0                     // operators, and exp of a cf64
    println(`${w} ${abs(w)} ${sin(0.5)}`)        // sin of an f64 is C's
    println(abs(exp(i * float64.pi) + 1.0) < 1e-15)  // true: f64.pi, a constant of the type
    println(2.0.sqrt(), " ", (0.5:float32).sin(), " ", z.exp(), " ", 1.0.i)   // the methods; 1.0.i is cf64(0, 1)
    println(3 - 4.i, " ", gcd(ci64(4, 7), ci64(1, -8)))   // Gaussian integers, ci64s: (3-4.i) (3+2.i)
    return 0
}
```

## Description

`modules/math.k` (#43, #148) is `math.h` and its complex counterpart,
as C's math and cmath are: the functions of `math.h` for `f64` and
`f32`, each a method too, `x.sin()`; the constants of each type as
attributes of it, `f64.pi`; `cf64` and `cf32`, complex numbers with `f64`
and `f32` parts, named by what each part is, `complexFloat64` and
`complexFloat32` by their long names (#150); and `x.i`, `x` rotated a quarter
turn on the Gaussian plane.

`ci64` (#819) is a Gaussian integer, a complex number of two `i64`s,
`complexInt64` by its long name: exact, where a `cf64` is rounded.

It is the prelude's (#591), as `RegExp` and `BigInt` are: a program
that names one of its names has it, with no import. Many languages
have these built in, JavaScript and Perl among them.

- **What names it**: a name the module declares, `sin`, `cf64`,
  `polar`, wherever the program writes it; and what it gives `f64` and
  `f32`, after a dot: `f64.tau`, `x.isnan`, `2.0.sqrt()`, `1.0.i`.
  - The names are read from the module itself: none is kept in the
    compilers.
  - A program that names none compiles as before, without it.
  - A name the program declares, `let log(what:cstr)`, names nothing
    there; its calls do, and the function stands beside math's, told
    apart by its types.
- **`#import <math>`** is accepted, and does nothing more.
  - Math is read where the prelude's is, before all else, wherever
    the import stands (#601): a file imported before it that names
    `cf64` and writes no import of math, as a module's header does
    not, has it all the same.
- **A type of the program's own** named `cf64`, `cf32`, `complexFloat64` or
  `complexFloat32` hides math's under the bare name, and `Kelvin.cf64` is
  math's (#600), as with a `RegExp` of its own.
  - It kept all of math out before; the rest of math is there now,
    `sqrt(2.0)` too.
- **A function of the program's own with the name and the types of
  one of math's**, `let log(x:f64):f64 { ... }`, is another function
  (#600): `log(x)` calls it and `Kelvin.log(x)` math's. See
  [namespace.md](namespace.md).
- **A variable of the program's top level named as one of math's
  functions**, `let exp = 2.5`, is the program's own (#604), where C
  refused it; `Kelvin.exp(x)` is math's.
- **`abs` of an integer** is Kelvin's now, of an `i64`: `abs(-3)` is
  an `i64`. With no import it was C's, of an `int`, which cut a larger
  number short.

### The functions of `math.h`

- **Each function** for an `f64` and an `f32`: `sin`, `cos`, `tan`,
  `asin`, `acos`, `atan`, `sinh`, `cosh`, `tanh`, `asinh`, `acosh`,
  `atanh`, `exp`, `exp2`, `expm1`, `log`, `log2`, `log10`, `log1p`,
  `sqrt`, `cbrt`, `floor`, `ceil`, `round`, `trunc`, `fabs`, `erf`,
  `erfc`, `tgamma`, `lgamma`, `pow`, `hypot`, `atan2`, `fmod`, `fmin`,
  `fmax`, `copysign` and `fma`.
  - Of an `f64` each is C's own, declared, so a number reaches it also
    where only C sees its type, as `tanh(atof(s))`.
  - Of an `f32` each is its `f` kind, `sinf`, so `sin(x)` of an `f32`
    gives an `f32`.
  - `abs` is of a float, `abs(-2.5)`, and of an `i64`; of an `i32` it
    is C's.
- **Each is a method too**, `x.sin()`, `x.pow(y)`, `x.atan2(y)`,
  `x.fma(y, z)`, which says which where it matters; Kelvin's
  overloading picks the one for the type anyway (#41).
  - A literal takes them, `2.0.sqrt()`, `(0.5:f32).sin()`.
- **The constants**, as attributes of the type (#133): `f64.tau`,
  `f64.e`, `f64.ln2`, `f64.ln10`, `f64.log2e`, `f64.log10e`,
  `f64.sqrt2`, `f64.epsilon`, `f64.max` and `f64.min`, and the same of
  `f32`, `f32.tau`, `f32.epsilon`.
  - `f64.pi`, `f64.infinity` and `f64.nan` were here too; they are the
    language's since #546, with no import, the same values:
    [floatingpoint.md](floatingpoint.md).
  - `f32.epsilon` is larger than `f64.epsilon`, as C's `FLT_EPSILON`
    is.
- **Tests**: `x.isnan`, `x.isinf` and `x.isfinite`; the core's
  `x.isNaN` (#382), `x.isInfinite` and `x.isFinite` (#384) need no
  import.
- **`x.i`** is `x` rotated a quarter turn: `1.0.i` is `cf64(0.0, 1.0)`,
  `(0.5:f32).i` a `cf32`, and `z.i` of a complex number is `z` times
  `i`, so `1.0.i.i` is `-1`.

### Complex numbers: `cf64` and `cf32`

- **The types**: `cf64`, with `real` and `imag` of `f64`, and `cf32`,
  with `f32` parts, structs: C99's `_Complex` is left out on purpose
  (#404), an error that names these; `complexFloat64` and
  `complexFloat32` are their aliases (#150), the same types by their
  long names.
  - They were `c64` and `c32`, `complex64` and `complex32`, until
    #818.
    - Those name nothing of the prelude now: a program that writes one
      is C's error, as of any name that is no type.
    - Each is a program's own to give, with no hiding of math's.
  - One of two `f128`s, `cf128`, is not made.
- **Making one**: `cf64(re, im)`, `cf64(re)`, `polar(r, theta)`,
  `(cf64){re, im}`, and `cf64(z)` of a `cf32` (or `cf32(z)` of a `cf64`);
  `cf64(text)` of its text, below.
- **Arithmetic**: `+ - * /` between two of one kind, or one and a real
  number of its parts' type (either way round), unary `-`, `==` and
  `!=`. `cf32` and `cf64` do not mix: convert one.
  - `+z` is `z`'s value, as of any type with a unary `-` (#563).
  - Each is written in `extend cf64 { }` as
    `static let +(a:Self, b:Self):Self` (#135, #140), and a mixed one
    as `static let +(a:Self, b:f64):Self`.
- **Powers**: `z ** w` is `pow(z, w)` (#380), of two of one kind or one
  and a real number of its parts' type, either way round: `i ** i` is
  `(0.20787957635076193+0.0.i)`, and `z **= 2.0` squares
  `z`.
  - It binds as Kelvin's `**` does ([operators.md](operators.md)):
    tighter than a prefix on its left, right to left.
- **The functions**: `conj`, `abs`, `arg`, `norm` (`abs` squared),
  `exp`, `log`, `sqrt`, `pow`, `sin`, `cos`, `tan`, `sinh`, `cosh`,
  `tanh` and their inverses, which take their principal values, with
  C99's branch cuts and its signs of zero on them.
  - Each is a method too, `z.exp()`, `z.abs()`, `z.pow(w)`; `z.pow`
    takes a `cf64`, since a method has one form per name, and `pow(z, x)`
    a real.
  - They keep their accuracy near 0 and ±1, and no step overflows where
    the result does not.
- **The text** of one is `(a+b.i)` (#570): `print` writes
  `cf64(1.5, -2.0)` as `(1.5-2.0.i)`, and so do a template, `${z}`, and
  `z.cstr`.
  - Each part is as `print` writes a float
    ([floatingpoint.md](floatingpoint.md)), and the imaginary part's
    sign joins the two: `(1.5+2.0.i)` of the conjugate.
    - A `nan` has no sign, so a `+` is written before it:
      `(nan+nan.i)`; an infinity has its own, `(inf-inf.i)`.
  - Both parts are always written, a zero with its sign:
    `(1.5+0.0.i)`, `(0.0+2.0.i)`, `(1.5-0.0.i)`, `(-0.0+2.0.i)`, and
    `(-0.0-0.0.i)` of two negative zeros.
  - A `cf32`'s is of its `f32` parts, `(0.100000001-2.0.i)`.
  - An element and a member are shown so too: `[(1.5-2.0.i), (0.0+1.0.i)]`
    and `{name: "h", z: (1.5-2.0.i)}`.
  - It is the type's `z.string`, a `String`
    ([structs.md](structs.md)), where a struct's derived text was,
    `{real: 1.5, imag: -2.0}`.
  - It pastes back as the number, `1.5-2.0.i`, and `cf64(text)` reads
    it, below, the sign of a zero too.
- `z.typename` is `cf64`, also through its alias.
- **`z.hex` and `z.dec`** are its parts' `.hex` and `.dec`
  ([floatingpoint.md](floatingpoint.md)) and `.i`, in parentheses, a
  `String` (#559).
  - `cf64(1.5, -2.0).hex` is `(+0x1.8p0-0x1p+1.i)`, and its `.dec`
    `(+1.5-2.0.i)`.
  - Each part's text has a sign, and the imaginary part's joins the
    two: `(+1.5+2.0.i)` of the conjugate.
    - A `nan` has none, so a `+` is written before it: `(nan+nan.i)`.
  - It pastes back as the number, a `cf64`: `+1.5-2.0.i` is 1.5 less
    `2.0.i`.
    - One sign of a zero is lost so: `(-0.0+2.0.i)` reads as
      `cf64(0.0, 2.0)`, since `-0.0 + 0.0` is `0.0`.
    - `inf` and `nan` are no names of Kelvin's.
  - A `cf32`'s is of its `f32` parts, `(+0.100000001-2.0.i)`.
  - There is no `z.oct` or `z.bin`, as a float has none.
  - Each writes both parts, a zero and its sign too:
    `cf64(1.5, -0.0).dec` is `(+1.5-0.0.i)`.
- **From text** (#569): the type reads its own text back, so
  `cf64(z.dec)`, `cf64(z.hex)` and `cf64(z.cstr)` are `z`, as
  `f64("1.5")` is 1.5.
  - It reads what `print` writes, `(1.5-2.0.i)`, and `(+1.5-2.0.i)`,
    each with its parentheses or with none, and the text of a struct
    of the two parts, `{real: 1.5, imag: -2.0}`, which `print` wrote
    before #570.
  - Each part is read as `f64(text)` reads it, so a hex float, `inf`
    and `nan` are read, and the sign of a zero is kept:
    `cf64("(-0.0+2.0.i)")` is `cf64(-0.0, 2.0)`.
  - A part alone is read, and the other is 0: `cf64("1.5")` is
    `cf64(1.5, 0.0)` and `cf64("2.0.i")` is `cf64(0.0, 2.0)`.
  - Spaces may come first and last, inside the parentheses or the
    braces, and about the sign that joins the parts:
    `cf64("1.5 - 2.0.i")` is `cf64(1.5, -2.0)`.
  - Text that is no complex number is an error, and gives a NaN in
    both parts: `cf64("abc")`, `cf64("")`, `cf64("1.5+2.0")`, with no
    `.i`, and `cf64("1.5x")`. All of the text is read.
  - `cf32(text)` is the same, of `f32` parts; the text is a `cstr`, or
    a `String` by reference, `cf64(&s)`.
- C99's special values for infinities and NaNs are not attempted,
  except for `sqrt` and division by an infinity.
- kelvinc compiles with `-ffp-contract=off`, so clang computes `a * b +
  c` with two roundings, as gcc does, and the results are the same with
  both.

### Gaussian integers: `ci64`

A complex number of two `i64`s (#819): `ci64(3, -4)`, or `3 - 4.i`.

- **The type**: `ci64`, a struct with `real` and `imag` of `i64`;
  `complexInt64` is its alias, its long name.
- **Making one**: `ci64(re, im)`, `ci64(re)`, `(ci64){re, im}`.
  - `n.i` of an `i64` is `ci64(0, n)`, and of a literal: `4.i`, `3 -
    4.i`.
    - Of an `i32` or a smaller one it is an error: `i64(k).i`.
  - `ci64(z)` of a `cf64` or a `cf32` cuts each part toward zero, as
    `i64(x)` does.
  - `cf64(z)` and `cf32(z)` of a `ci64` are its parts as floats.
- **Operators**: `+`, `-`, `*`, `/`, `%` and unary `-`, with a `ci64`
  or an `i64` on either side; `==` and `!=`; `+=` and its kin.
  - `+`, `-` and `*` are exact; a part past an `i64` is C's, as an
    `i64`'s own is.
  - `a / b` is cut toward zero in each part, as C's quotient of
    integers is: `a` times `b`'s conjugate, each part divided by `b`'s
    norm.
    - `ci64(7) / ci64(2)` is `(3+0.i)` and `ci64(-7) / ci64(2)`
      `(-3+0.i)`, as `7 / 2` and `-7 / 2` are.
    - It is reckoned in 128 bits, and right for parts of any `i64`.
  - `a % b` is `a - a / b * b`, what the quotient leaves.
    - Its norm may be greater than `b`'s, less than twice it: it is
      no remainder of Euclid's, which `gcd` takes.
  - By 0 each is an `i64`'s division by 0, the platform's: 0 in each
    part where `7 / n` of a zero `n` is 0, and the end of the program
    where that is one (#821).
  - A `ci64` and a `cf64` do not mix, and it has no `<`: errors.
- **`gcd(a, b)`**, also `a.gcd(b)`: the greatest common divisor,
  Euclid's, each step by the nearest quotient.
  - Of the four that differ by a unit, `1`, `i`, `-1` and `-i`, it is
    the one of `real > 0` and `imag >= 0`: `gcd(ci64(4, 7), ci64(1,
    -8))` is `(3+2.i)`.
  - `gcd` of two zeros is 0.
- **`z ** n`**, `pow(z, n)` and `z.pow(n)`: `z` to an `i64`, by
  squaring.
  - `n` is 0 or more, as an integer's exponent is: a negative one ends
    the program with a message.
- **Parts**: `conj(z)`; `norm(z)`, `real² + imag²`, an `i64`; `abs(z)`
  and `arg(z)`, `f64`s.
  - Each is a method too, and `z.i` is `z` times `i`.
- **Its text**: `println` shows `ci64(3, -4)` as `(3-4.i)`, both parts
  always, and so do `${z}`, `z.string` and `z.cstr`.
  - It pastes back as the number: `3-4.i` is 3 less `4.i`.
  - `z.dec` is `(+3-4.i)` and `z.hex` `(+0x3-0x4.i)`, its parts'
    texts.
  - `ci64(text)` reads each: `(3-4.i)`, `(+3-4.i)`, `{real: 3, imag:
    -4}`, with spaces about, or a part alone, `3`, `4.i`.
    - `ci64(text, base)` reads digits of the base, 2 to 36, as
      `i64(text, base)` does: `ci64(z.hex, 16)` is `z`.
    - Text that is none is 0, `ci64("abc")` and `ci64("1.5")`: an
      integer has no NaN.
    - A part may end in a `BigInt`'s `n`, `(3n-4n.i)`, a `CBI`'s text
      (#820).
- **Of any size** it is `<BigNum>`'s `CBI`, of two `BigInt`s
  ([bignum.md](bignum.md), #820): `CBI(z)` of a `ci64`, and `ci64(z)`
  of a `CBI`.
- Not made: `ci32` and smaller ones, and the primes among Gaussian
  integers.

### Numbers of any size: `<BigNum>`

math's functions take a `BigRat`, a `CBR`, a `BigFloat` and a `CBF`
too, each to a precision, where a program imports `<BigNum>` (#590):
`sqrt(BigRat(2), 64)`, `exp(BigFloat(1))`, `sin(CBF(1, 2))`.

- `CBR` and `CBF` are complex numbers of two `BigRat`s and of two
  `BigFloat`s, as a `cf64` is of two `f64`s.
- They are described with the library, in [bignum.md](bignum.md),
  since #592; they were here before.

## Where it lives

`modules/math.k`, written in Kelvin: C's own functions of `math.h` declared, overloads for `f32` and the complex types, `extend` blocks of methods and type attributes, and `typealias` (#149) for the two aliases. It is a module of the prelude (#591): `make` builds it with `kelvinc --prelude` into `modules/math.kh`, its declarations, and an object that libkelvin holds, as `BigInt`'s is, so two objects of one program that both use it link, which two copies of its source did not. Its functions of a `BigRat`, a `CBR`, a `BigFloat` and a `CBF`, and the two complex types, are `modules/BigNum.k`'s ([bignum.md](bignum.md)).

## Functions

<!-- fragment -->
```swift
sin(x:float64):float64, sin(x:float32):float32, sin(z:cf64):cf64, sin(z:cf32):cf32   // and so for each function above
pow(x:float64, y:float64):float64, pow(z:cf64, w:cf64):cf64, pow(z:cf64, x:float64):cf64
abs(x:float64):float64, abs(x:float32):float32, abs(n:int64):int64, abs(z:cf64):float64, abs(z:cf32):float32
conj(z:cf64):cf64, arg(z:cf64):float64, norm(z:cf64):float64                   // and of a cf32
cf64(real:float64, imag:float64):cf64, cf64(real:float64):cf64, cf64(z:cf32):cf64, polar(r:float64, theta:float64):cf64
cf64(text:cstr):cf64, cf32(text:cstr):cf32                                      // and of a String by reference (#569)
ci64(real:int64, imag:int64):ci64, ci64(real:int64):ci64, ci64(z:cf64):ci64, cf64(z:ci64):cf64   // a Gaussian integer (#819)
ci64(text:cstr):ci64, ci64(text:cstr, base:int64):ci64                          // and of a String by reference
conj(z:ci64):ci64, norm(z:ci64):int64, abs(z:ci64):float64, arg(z:ci64):float64
gcd(a:ci64, b:ci64):ci64, pow(z:ci64, n:int64):ci64
```

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| `f64`, `f32` | `.sin()`, `.exp()`, `.sqrt()`, `.floor()`, ... | the function of `math.h`, as `x.sin()` |
| | `.pow(y)`, `.atan2(y)`, `.hypot(y)`, `.fmod(y)`, `.fmin(y)`, `.fmax(y)`, `.copysign(y)`, `.fma(y, z)` | the two- and three-argument ones |
| | `.abs()` | `fabs` |
| | `.isnan`, `.isinf`, `.isfinite` | tests, a `bool` |
| | `.i` | a `cf64` or `cf32`: the value rotated a quarter turn |
| `f64.`, `f32.` | `.tau`, `.e`, `.ln2`, `.ln10`, `.log2e`, `.log10e`, `.sqrt2`, `.epsilon`, `.max`, `.min` | the constants, attributes of the type; `.pi`, `.infinity` and `.nan` need no import (#546) |
| `cf64`, `cf32` | `.real`, `.imag` | the parts, fields |
| | `.exp()`, `.log()`, `.sqrt()`, `.sin()`, ..., `.conj()` | the function, as `z.exp()` |
| | `.abs()`, `.arg()`, `.norm()` | an `f64` or `f32` |
| | `.pow(w)` | `z` to the power `w`, a `cf64` or `cf32` |
| | `z ** w` | `pow(z, w)`, with a `cf64`, a `cf32` or a real number of its parts' type on either side (#380) |
| | `.i` | `z` times `i` |
| | `.string`, `${z}`, `println(z)` | `(1.5-2.0.i)`: each part as `print` writes a float, the imaginary part's sign joining them, both parts always; a `String` (#570) |
| | `.cstr` | the same text, a `cstr` |
| | `.hex`, `.dec` | `(+0x1.8p0-0x1p+1.i)` and `(+1.5-2.0.i)`: its parts' texts and `.i`, a `String` (#559) |
| | `cf64(text)`, `cf32(text)` | of its text: `(1.5-2.0.i)`, `(+1.5-2.0.i)`, `{real: 1.5, imag: -2.0}`, or a part alone, `1.5`, `2.0.i`; a `cstr` or a `String` by reference; text that is none is a NaN in both parts (#569) |
| `i64` | `.i` | a `ci64`: `ci64(0, n)`, as `4.i` (#819) |
| `ci64` | `.real`, `.imag` | the parts, fields, `i64`s (#819) |
| | `.conj()`, `.gcd(w)`, `.pow(n)`, `.i` | a `ci64`: the conjugate, the greatest common divisor, `z` to an `i64` of 0 or more, `z` times `i` |
| | `.norm()` | `real² + imag²`, an `i64` |
| | `.abs()`, `.arg()` | an `f64` |
| | `z / w`, `z % w` | the quotient, cut toward zero in each part, and what it leaves |
| | `z ** n` | `pow(z, n)` |
| | `.string`, `${z}`, `println(z)`, `.cstr` | `(3-4.i)`, both parts always |
| | `.hex`, `.dec` | `(+0x3-0x4.i)` and `(+3-4.i)`, `String`s |
| | `ci64(text)`, `ci64(text, base)` | of its text, digits of the base; 0 of text that is none |

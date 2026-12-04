# Complex numbers: of floats, of integers, and of any size

A number of two parts, real and imaginary, named by what its parts are: `cf64`, `cf32` and `cf128` of floats, `ci64` and `ci128` of integers, with no import; `CBR`, `CBF` and `CBI` of numbers of any size, with `#import <BigNum>`.

## Synopsis

```swift
let main():int32 {
    let z = cf64(1.0, 2.0)                       // or 1.0 + 2.0.i
    println(z * z, " ", z.conj(), " ", abs(cf64(3.0, 4.0)))   // (-3.0+4.0.i) (1.0-2.0.i) 5.0
    println(exp(cf64(0.0, 0.0)), " ", 1.0.i * 1.0.i)          // (1.0+0.0.i) (-1.0+0.0.i)
    let g = 3 - 4.i                              // a Gaussian integer, a ci64
    println(g, " ", g * g, " ", g.norm(), " ", gcd(ci64(4, 7), ci64(1, -8)))   // (3-4.i) (-7-24.i) 25 (3+2.i)
    return 0
}
```

## Description

A complex number is a struct of two parts, `real` and `imag`. Its name
says what the parts are (#818):

| Type | Parts | Long name | Import | Its arithmetic | Shown as |
|---|---|---|---|---|---|
| `cf64` | two `f64`s | `complexFloat64` | none | rounded, as an `f64`'s | `(1.5-2.0.i)` |
| `cf32` | two `f32`s | `complexFloat32` | none | rounded, as an `f32`'s | `(1.5-2.0.i)` |
| `cf128` | two `f128`s | `complexFloat128` | none | rounded, as an `f128`'s | `(1.5-2.0.i)` |
| `ci64` | two `i64`s | `complexInt64` | none | exact; `/` cut toward zero | `(3-4.i)` |
| `ci128` | two `i128`s | `complexInt128` | none | exact; `/` cut toward zero | `(3-4.i)` |
| `CBR` | two `BigRat`s | `complexBigRat` | `<BigNum>` | exact, `/` too | `((1n/2n)+(-1n/3n).i)` |
| `CBF` | two `BigFloat`s | `complexBigFloat` | `<BigNum>` | rounded to a precision | `(0.1-0.2.i)` |
| `CBI` | two `BigInt`s | `complexBigInt` | `<BigNum>` | exact; `/` cut toward zero | `(3n-4n.i)` |

- **The names**: `cf` is a complex of floats and `ci` one of
  integers, with the size of each part; `CB` is a complex of Bigs,
  `R` a rational, `F` a float, `I` an integer.
  - Those that own what they hold begin with a capital, as every
    owner does ([ownership.md](ownership.md)).
- **What each has**:
  - its parts, `z.real` and `z.imag`, fields;
  - `+`, `-`, `*`, `/`, unary `-`, `==` and `!=`, with a number of its
    parts' type on either side;
  - `conj(z)` and `norm(z)`, each a method too, and `z.i`, `z` times
    `i`;
  - `x.i` of a part's type, the number rotated a quarter turn: `2.0.i`
    is a `cf64`, `2.i` a `ci64`, `2n.i` a `CBI`, `n.i` of an `i128` a
    `ci128`, and `x.i` of an `f128` a `cf128`.
- **Its text** is its parts' texts, a sign between them and `.i`, in
  parentheses: `(1.5-2.0.i)`.
  - It pastes back as the number, `1.5-2.0.i` being 1.5 less `2.0.i`.
  - `T(text)` reads it, of each type.
- **They do not mix**: an operator of two kinds is an error. Convert
  one:
  - `cf64(z)` of a `cf32`, a `ci64`, a `CBR`, a `CBF` and a `CBI`,
    and of a `cf128` with `<BigNum>`; `cf128(z)` of a `cf64`, a
    `cf32`, a `ci64` and a `CBF`, with it too;
  - `ci64(z)` of a `cf64`, a `cf32`, a `ci128` and a `CBI`; `ci128(z)`
    of a `ci64`, a `cf64`, a `cf32` and a `CBI`; `CBI(z)` of a `ci64`
    and a `ci128`;
  - `CBR(z)` of a `CBF` and a `CBI`; `CBF(z)` of a `cf64`, a `CBR`
    and a `cf128`.
- **No order**: a complex number has no `<`.
- **C99's `_Complex`** is left out on purpose (#404): the word is an
  error that names `cf64` and `cf32`.

### Of floats: `cf64` and `cf32`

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
  - One of two `f128`s is `cf128`, below.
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

### Of two f128s: `cf128`

`cf128` (#832) is a complex number of two `f128`s
([floatingpoint.md](floatingpoint.md#f128-ieee-754s-binary128)), `complexFloat128` by its long name: the prelude's
with no import, as `f128` is.

- **Making one**: `cf128(re, im)` and `cf128(re)`, of `f128`s, of
  `f64`s or of `i64`s; `(cf128){re, im}`; `x.i` of an `f128`.
  - A literal there is an `f128`, exactly: `cf128(0.1, 0.2)` is of the
    nearest `f128`s to a tenth and to a fifth, not of the `f64`s made
    wider.
    - Where every other argument is an `f128`, or a literal too;
      beside an `f64` or an `i64` variable a literal is as the
      variable is, `cf128(d, 0.25)`.
- **Operators**: `+`, `-`, `*`, `/` and unary `-`, with a `cf128`, an
  `f128` or any other number but a `clongdouble` on either side, made
  an `f128` first (#843); `==` and `!=`; `+=` and its kin.
  - Each part is an `f128`'s result, rounded as it is; `a * b` and
    `a / b` are of several, and are not the nearest to what they are
    exactly.
  - A literal beside a `cf128` is an `f128`, exactly: `z * 0.1`.
  - `a / b` is by Smith's algorithm, as a `cf64`'s; by 0 an infinity
    or a NaN in each part, and by an infinity 0.
  - A `cf128` and a `cf64` do not mix, and it has no `<`: errors.
- **Parts**: `conj(z)`; `norm(z)`, `real² + imag²`; `abs(z)`, the
  nearest `f128` to its magnitude, with no overflow where the norm
  has one. Each is a method too; `z.i` is `z` times `i`.
- **Its text**: `println` shows `cf128(1.5, -2)` as `(1.5-2.0.i)`, each
  part an `f128`'s text, every digit of 36, both parts always.
  - `z.dec` is `(+1.5-2.0.i)` and `z.hex` `(+0x1.8p0-0x1p+1.i)`.
  - `cf128(text)` reads each, and a part alone, `1.5`, `2.0.i`, and
    `{real: 1.5, imag: -2.0}`, as `cf64(text)` does; text that is none
    is a NaN in both parts.
- **Its functions** (#833, #837, #842) need no import, as an
  `f128`'s need none, each a function and a method: `exp(z)`,
  `z.exp()`.
  - `exp`, `log`, `sqrt`; `sin`, `cos`, `tan`, `asin`, `acos`, `atan`;
    `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh`; `pow(z, w)`,
    with an `f128` on either side too, and `z ** w`; `arg(z)`, its
    angle, an `f128`.
  - Each part is reckoned in an f128's working number of 256 bits
    ([floatingpoint.md](floatingpoint.md#f128-ieee-754s-binary128), #835), with no heap, and rounded once: the
    nearest `f128` to what it is exactly, but where that lies within 2
    to the -120 of the middle of two.
    - By forms that lose no bits where two numbers all but cancel: a
      logarithm by the unit circle, `asin` and `acos` by 1, `atan` by
      `i`, and a part far below the other.
    - They were `CBF`'s ([bignum.md](bignum.md)), with `#import
      <BigNum>`, each part to 180 bits and within 2 to the -67; a
      program that imports it has them as it had.
    - A part too small for any f128 is a zero with its sign, where it
      was `0.0`: `exp` of `(-20000.0+2.0.i)` is `(-0.0+0.0.i)`.
  - `pow(z, w)` (#842) is e to `w log z`, whose angle, the imaginary
    part, may be great: each part is reckoned to 2 to the -250 of
    `|z ** w|` times the angle, where that is past 1, and rounded once.
    - So it is the nearest f128, but where it lies within 2 to the
      -120 of the middle of two, where the angle is below 2 to the 16
      and the part not far below the other; past them the margin
      shrinks as they grow. 6300 results against mpmath, of angles up
      to 2 to the 120, were each the nearest.
    - An angle past 2 to the 60 is brought within a quarter turn by 2
      / pi's bits, as an f128's sine is; past 2 to the 250, where no
      bit of it is known, it is a NaN.
    - On an axis and on a diagonal, of a real `w`, and of any `w` where
      `z` is 1, -1, `i` or `-i`, the angle is counted in eighths of a
      turn, exactly: `(-1) ** 0.5` is `(0.0+1.0.i)`, `(1 + i) ** 2` is
      `(0.0+2.0.i)` and `i ** i` is real.
    - At its ends it is as `CBF`'s was: a zero is read with no sign,
      an infinity or a NaN on either side makes a NaN, `0 ** w` is 0
      of a `w` whose real part is above 0, and a part that is 0 is
      `0.0`; but one too small for any f128 is a zero with its sign,
      as `exp`'s.
    - It was `CBF`'s, with `#import <BigNum>` (#833), some 14
      microseconds a call now.
  - The inverse functions take their principal values, with C99's
    branch cuts, and a zero's sign says which side of a cut: `sqrt` of
    `(-4.0+0.0.i)` is `(0.0+2.0.i)`, and of `(-4.0-0.0.i)` `(0.0-2.0.i)`.
  - A literal beside a `cf128` in `pow` is an `f128`, exactly: `pow(z,
    0.5)`, `pow(2, z)`. A variable is converted (#844), `pow(z, d)` of
    an `f64` is `pow(z, f128(d))`.
  - With them, what the prelude's `cf128` could not name, a module of
    the prelude being built without math: `cf128(z)` of a `cf64`, a
    `cf32`, a `ci64` and a `CBF`; `cf64(z)` and `CBF(z)` of a `cf128`.

### Of integers, Gaussian integers: `ci64` and `ci128`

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
  - A float there is refused, as a rational's is (#878): `z * d` of an
    f64 is `'*' of ci64 takes an i64 here, and this is an f64: write
    i64(d) to cut it`.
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
- **`ci128`** (#830) is the same of two `i128`s, `complexInt128` by
  its long name: `ci128(re, im)`, and `n.i` of an `i128`.
  - It has what a `ci64` has: the operators, with a `ci128` or an
    `i128` on either side, an `i64` too; `gcd`, `**`, `conj`, `norm`,
    an `i128`, `abs` and `arg`; its text, and `ci128(text)`.
  - A literal's `4.i` is a `ci64` still: `ci128(0, 4)`, or `n.i` of an
    `i128`.
  - Its quotient is reckoned in 256 bits, and right for parts of any
    `i128`; by 0 it is an `i128`'s division by 0, the platform's.
  - `ci128(z)` of a `ci64`, of a `cf64` and a `cf32`, each part toward
    zero, and of a `CBI`, each part the nearest `i128`; `ci64(z)` of a
    `ci128` is each part the nearest `i64`.
  - A `ci128` and a `ci64` do not mix: convert one.
- **`z.isGaussianPrime`** (#831), of a `ci64`, a `ci128` and a `CBI`,
  comes with `#import <GaussianPrime>`: whether `z` is a Gaussian
  prime, a `bool`.
  - One part 0 and the other's magnitude a prime that leaves 3 by 4,
    or neither 0 and the norm a prime: `1 + 1.i` and `ci64(3)` are,
    `ci64(2)` and `ci64(5)` are not. See [prime.md](prime.md).
- Not made: `ci32` and smaller ones.

### Of any size: `CBR`, `CBF` and `CBI`

They come with `#import <BigNum>`, and are described with it, in
[bignum.md](bignum.md).

- **`CBR`**, of two `BigRat`s: exact in `+ - * /`; its `abs`, `arg`
  and math's functions to a precision.
- **`CBF`**, of two `BigFloat`s: each part rounded to
  `BigFloat.precision` bits; math's functions of it.
- **`CBI`**, of two `BigInt`s: a Gaussian integer of any size, with
  what a `ci64` has, `gcd` and `**` too.

## Where it lives

- `cf128`: `modules/f128.k`, the prelude's `f128`'s module, which a
  program that names `cf128` or `complexFloat128` has.
- `cf64`, `cf32`, `ci64` and `ci128`: `modules/math.k`, a module of the prelude
  (#591), with no import; [math.md](math.md) says how a name brings it
  in.
  - They were described in math.md until #829.
- `CBR`, `CBF` and `CBI`: `modules/BigNum.k`, `#import <BigNum>`.

## Functions

<!-- fragment -->
```swift
conj(z:cf64):cf64, arg(z:cf64):float64, norm(z:cf64):float64                   // and of a cf32
cf64(real:float64, imag:float64):cf64, cf64(real:float64):cf64, cf64(z:cf32):cf64, polar(r:float64, theta:float64):cf64
cf64(text:cstr):cf64, cf32(text:cstr):cf32                                      // and of a String by reference (#569)
ci64(real:int64, imag:int64):ci64, ci64(real:int64):ci64, ci64(z:cf64):ci64, cf64(z:ci64):cf64   // a Gaussian integer (#819)
ci64(text:cstr):ci64, ci64(text:cstr, base:int64):ci64                          // and of a String by reference
conj(z:ci64):ci64, norm(z:ci64):int64, abs(z:ci64):float64, arg(z:ci64):float64
gcd(a:ci64, b:ci64):ci64, pow(z:ci64, n:int64):ci64
ci128(real:int128, imag:int128):ci128, ci128(z:ci64):ci128, ci64(z:ci128):ci64, gcd(a:ci128, b:ci128):ci128   // and the rest, as a ci64's (#830)
exp(z:cf64):cf64, sin(z:cf64):cf64, pow(z:cf64, w:cf64):cf64, pow(z:cf64, x:float64):cf64   // and so for each of math's, and of a cf32
cf128(real:float128, imag:float128):cf128, cf128(real:float128):cf128      // and of float64s, and of int64s (#832)
cf128(text:cstr):cf128, conj(z:cf128):cf128, norm(z:cf128):float128, abs(z:cf128):float128
exp(z:cf128):cf128, sqrt(z:cf128):cf128, asin(z:cf128):cf128, arg(z:cf128):float128   // and so for each function (#833, #837)
pow(z:cf128, w:cf128):cf128, pow(z:cf128, x:float128):cf128, pow(x:float128, w:cf128):cf128   // (#833, #842)
cf128(z:cf64):cf128, cf128(z:CBF):cf128, cf64(z:cf128):cf64, CBF(z:cf128):CBF                             // with <BigNum>
```

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| `f64`, `f32` | `.i` | a `cf64` or a `cf32`: the value rotated a quarter turn |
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
| `f128` | `.i` | a `cf128`: `cf128(0, x)` (#832) |
| `cf128` | `.real`, `.imag` | the parts, fields, `f128`s (#832) |
| | `+`, `-`, `*`, `/`, prefix `-`, `==`, `!=` | each part an `f128`'s, with a `cf128`, an `f128`, an `i64` or an `f64` on either side; a literal there an `f128` |
| | `.conj()`, `.norm()`, `.abs()`, `.i` | the conjugate; `real² + imag²` and the magnitude, the nearest, `f128`s; `z` times `i` |
| | `.string`, `${z}`, `println(z)`, `.cstr` | `(1.5-2.0.i)`: each part an `f128`'s text, both always |
| | `.hex`, `.dec` | `(+0x1.8p0-0x1p+1.i)` and `(+1.5-2.0.i)`, `String`s |
| | `cf128(text)` | of its text, as `cf64(text)`; a NaN in both parts of text that is none |
| | `.exp()`, `.log()`, `.sqrt()`, `.sin()`, ..., `.atanh()` | the function, each part the nearest `f128`, in a working number of 256 bits, with no import (#833, #837) |
| | `.arg()` | its angle, an `f128` |
| | `.pow(w)`, `z ** w` | `pow(z, w)`, in a working number of 256 bits, with no import, with a `cf128`, an `f128`, an `i64` or an `f64` on either side (#833, #842) |
| | `cf128(z)`, `cf64(z)`, `CBF(z)` | with `<BigNum>`: of a `cf64`, a `cf32`, a `ci64` and a `CBF`; a `cf64` and a `CBF` of a `cf128` |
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
| `i128` | `.i` | a `ci128`: `ci128(0, n)` (#830) |
| `ci128` | `.real`, `.imag` | the parts, fields, `i128`s (#830) |
| | all that a `ci64` has | the same, of `i128`s: `.norm()` an `i128`, the operators with an `i128` on either side, `ci128(text)`, `ci128(text, base)` |
| `ci64`, `ci128` | `.isGaussianPrime` | with `#import <GaussianPrime>`, whether it is a Gaussian prime, a `bool` ([prime.md](prime.md), #831) |
| `CBR`, `CBF`, `CBI` | all of [bignum.md](bignum.md)'s | the complex numbers of any size |

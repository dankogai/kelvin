# BigNum: `#import <BigNum>`

The numbers of any size, in one library: `BigFloat`, a float of any precision, `CBR` and `CBF`, complex numbers of two `BigRat`s and of two `BigFloat`s, math's functions of a `BigRat`, a `CBR`, a `BigFloat` and a `CBF`, and `CBI`, a Gaussian integer of two `BigInt`s.

## Synopsis

```swift
#import <BigNum>

let main():int32 {
    let x = BigFloat(1) / 3                      // a third, to 256 bits
    println(x, " ", sqrt(BigFloat(2)))           // 0.333333333333333333333333333333333333333333333333333333333333333333333333333335 1.4142135623730950488016887242096980785696718753769480731766797379907324784621
    println(CBF(1, 2) / CBF(3, 4), " ", abs(CBF(3, 4)))   // (0.44+0.08.i) 5.0
    let z = CBR(1n.over(2n), 1n.over(3n))        // of two BigRats, exact
    println(z * z, " ", sqrt(1n.over(4n)), " ", BigRat.pi(16))   // ((5n/36n)+(1n/3n).i) (1n/2n) (205887n/65536n)
    println(sqrt(2.0), " ", rat64(1, 3) + rat64(1, 6))   // 1.4142135623730951 (1/2): math's and Rational's come with it
    println((3n - 4n.i) ** 2, " ", gcd(CBI(4, 7), CBI(1, -8)))   // (-7n-24n.i) (3n+2n.i): Gaussian integers, CBIs
    return 0
}
```

## Description

`<BigNum>` (#590) is the one import of the numbers that have no fixed
size. It is built on `BigInt`, the prelude's
([bigint.md](bigint.md)), on [math](math.md), and on `BigRat`, which
is `<Rational>`'s ([rational.md](rational.md)).

- **What it has**:
  - `BigFloat` (#576), a floating-point number whose mantissa is a
    `BigInt`, rounded to `BigFloat.precision` significant bits: it
    has a document of its own, [bigfloat.md](bigfloat.md).
  - `CBR` (#552), `complexBigRat` by its alias, a complex number of
    two `BigRat`s, exact in `+ - * /`: below.
  - `CBF` (#581), `complexBigFloat` by its alias, a complex number of
    two `BigFloat`s: below.
  - the sines and their inverses of an `f128` (#815,
    [f128.md](f128.md)) and the functions of a `cf128` (#833,
    [complex.md](complex.md)), the prelude's: each `BigFloat`'s or
    `CBF`'s at 180 bits, rounded once. An f128's other functions need
    no import (#835).
  - math's functions, `sqrt`, `exp`, `log`, `pow`, the trigonometric
    and hyperbolic ones and their inverses, of a `BigRat` (#553), a
    `CBR` (#554), a `BigFloat` (#580) and a `CBF` (#582), each to a
    precision, and each a method too: below.
    - They were described in [math.md](math.md) until #592, which
      has the functions of an `f64` and of a `cf64` still.
  - `CBI` (#820), `complexBigInt` by its alias, a Gaussian integer of
    two `BigInt`s, exact in all it has: below.
- **What it imports** is the program's too: `<math>`, with the
  functions of an `f64` and `cf64`, and `<Rational>`, with `rat64` and
  down and `BigRat`.
  - A program that writes `#import <math>` or `#import <Rational>`
    beside it has them once.
- **`<Rational>` alone** is as it was: `rat64`, `rat32`, `rat16` and
  `rat8`, and `BigRat` with its exact arithmetic.
  - It has no `CBR` and no function of math: those are `<BigNum>`'s.
  - With `<math>` beside it there are none either, where there were
    before #590, by an overlay.
- **The names of the types stay**: `BigFloat`, `CBF`, `CBR`,
  `complexBigFloat` and `complexBigRat` are what they were. It is the
  import that is renamed.
- **`#import <BigFloat>` is no more**: it is an error that says to
  write `#import <BigNum>`.

### Exact complex numbers: `CBR`

`CBR` (#552) is a complex number of two `BigRat`s, fractions of any
size ([rational.md](rational.md)): every result is exact.

```swift
#import <BigNum>

let main():int32 {
    let z = CBR(1n.over(2n), 1n.over(3n))        // or complexBigRat(...), by the alias
    println(z * z.conj(), " ", norm(z))           // ((13n/36n)+(0n/1n).i) (13n/36n)
    println(1 / CBR(3, -4))                       // ((3n/25n)+(4n/25n).i)
    println(abs(cf64(CBR(3, -4))))                 // 5.0, by way of a cf64
    return 0
}
```

- **The type**: `CBR`, with `real` and `imag` of `BigRat`, a struct;
  `complexBigRat` is its alias, as `complexFloat64` is `cf64`'s.
  - It is `<BigNum>`'s: a program with `<math>` and `<Rational>` and
    no `<BigNum>` neither sees it nor compiles it.
  - It was an overlay's before #590, `modules/math+Rational.k`, read
    where the two were both imported (#551, [modules.md](modules.md)).
- **Making one**: `CBR(re, im)` and `CBR(re)` of BigRats, of BigInts or
  of `i64`s, and `(CBR){re, im}` of two BigRats.
- **Arithmetic**: `+ - * /`, unary `-`, `==` and `!=`, between two, or
  one and a `BigRat`, a `BigInt` or an `i64`, either way round.
  - Nothing rounds and nothing overflows: `CBR(1, 1)` multiplied up to
    its 128th power is `2^64`, exactly.
  - `z / 0` is infinite, each part a BigRat's infinity by the part's
    sign: `CBR(1, -1) / 0` is `((1n/0n)+(-1n/0n).i)`.
    - A part that is 0 stays 0 beside one that is none (#571), since
      a rational's 0 is exactly 0: `CBR(1) / CBR(0)` is
      `((1n/0n)+(0n/1n).i)` and `CBR(0, 1) / 0` is
      `((0n/1n)+(1n/0n).i)`.
    - So by a `CBR`, a `BigRat`, a `BigInt` or an `i64` that is 0,
      and of each by a `CBR` that is 0, `1 / CBR(0)`.
    - `0 / 0` has NaN parts, which equal nothing, and a NaN part of
      `z` makes no 0 of the other.
    - A `cf64`'s is C's, of floats: `cf64(1.0) / cf64(0.0)` is
      `(inf+nan.i)`, a float's `0.0 / 0.0` being a `nan`.
  - By an infinity it is 0, as a `cf64`'s.
  - By a real `CBR`, one with an imaginary part of 0, it is part by
    part, as by a `BigRat`, and by an imaginary one too, with a
    quarter turn (#572).
    - What is finite is the same, exact.
    - An infinite `z` keeps a part that is 0: with `inf` a BigRat's
      infinity, `CBR(inf, 0) / CBR(2)` is `((1n/0n)+(0n/1n).i)`, where
      its imaginary part was 0 times an infinity, a NaN, and
      `CBR(inf, 0) / CBR(0, 2)` is `((0n/1n)+(-1n/0n).i)`.
    - The sign is the quotient's: `CBR(inf, 0) / CBR(-2)` is
      `((-1n/0n)+(0n/1n).i)`.
    - So by a negative `BigRat`, `BigInt` or `i64` (#574), as a
      BigRat's infinity divided by one has its sign:
      `CBR(inf, 0) / -2` is `((-1n/0n)+(0n/1n).i)`.
  - Times a real `CBR`, or an imaginary one, it is the other scaled,
    part by part, as times a `BigRat`, either way round (#573).
    - What is finite is the same, exact.
    - Times an infinity a part that is 0 stays 0 beside one that is
      none, as by 0: `CBR(1) * CBR(inf, 0)` is `((1n/0n)+(0n/1n).i)`,
      where its imaginary part was 0 times an infinity, a NaN, and
      `CBR(0, 1) * inf`, of a BigRat's infinity, is
      `((0n/1n)+(1n/0n).i)`.
    - An imaginary one turns it a quarter: `CBR(inf, 0) * CBR(0, 2)`
      is `((0n/1n)+(1n/0n).i)`.
    - 0 times an infinity is NaNs in both parts, whichever is the 0:
      `CBR(0) * CBR(inf, 0)`.
    - Of two numbers of two parts each it is the formula's:
      `CBR(inf, inf) * CBR(1, 1)` has a NaN, an infinity less an
      infinity.
- **What stays rational**: `conj(z)` and `norm(z)`, a `BigRat`, each a
  method too; `z.i` is `z` times `i`, and `r.i` of a BigRat is
  `CBR(0, r)`.
- **What does not** takes a precision (#554), as a BigRat's functions
  do, below: `abs`, `arg`, `sqrt`, `exp`, `log`, `pow`, `sin` and the
  rest, `exp(z, 64)`, `z.sqrt()`.
  - `cf64(z)` is the nearest `cf64`, where 53 bits will do.
  - No `CBR` is made of a `cf64`: Rational makes no fraction of a float.
- **The text** of one is `(a+b.i)` too (#570): `print` writes
  `CBR(1n.over(2n), -1n.over(3n))` as `((1n/2n)+(-1n/3n).i)`, and so
  does a template.
  - Each part is a BigRat's text, in its own parentheses
    ([rational.md](rational.md)), with a `+` always between them, as
    `z.hex` lays it out: the sign is the part's own.
  - Both parts are always written: `((3n/1n)+(0n/1n).i)`, and
    `((0n/0n)+(0n/0n).i)` of NaNs.
  - It is `z.string`, a `String` of any length, which `print` shows
    whole; `z.cstr` is the same text, cut at 256 bytes.
  - `CBR(text)` reads it back (#569), as `BigRat(text)` a part's
    (#565).
- **`z.hex`, `z.oct` and `z.bin`** are `(real.hex+imag.hex.i)` and its
  kin, a `String` (#559): `((+0x1n/0x2n)+(-0x1n/0x3n).i)`.
  - Each part is a BigRat's text, in its own parentheses
    ([rational.md](rational.md)), so a `+` is always between them.
- **From text** (#569): `CBR(text)` reads what `print` writes, and
  `CBR(text, base)` in a base, so `CBR(&z.string)`, `CBR(z.hex, 16)`,
  `CBR(z.oct, 8)` and `CBR(z.bin, 2)` are `z`.
  - It reads `((1n/2n)+(-1n/3n).i)`, with the outer parentheses or
    with none, and the text of a struct of the two parts,
    `{real: (1n/2n), imag: (-1n/3n)}`, which `print` wrote before #570.
  - A part is a BigRat's text, as `BigRat(text, base)` reads it,
    exactly: in parentheses of its own, which a sign may come before,
    or bare, so `CBR("(1.5+2.5.i)")` and `CBR("1/2-1/3.i")` are read.
  - Spaces may be about the sign that joins the parts, as a `cf64`'s:
    `CBR("(1/2) - (1/3).i")`.
  - A part alone is read, and the other is 0: `CBR("(1/2)")`,
    `CBR("3")` and `CBR("(1/3).i")`.
  - Text that is no `CBR` is an error, and gives a NaN in both parts,
    each `(0n/0n)`: `CBR("abc")`, `CBR("1+2")`, `CBR("1x")`.
  - From base 19 up `i` is a digit, so there `2.i` is a number and
    `(2).i` the imaginary one.

### Functions of a `BigRat` and of a `CBR`, to a precision

math's functions ([math.md](math.md)) take a `BigRat` (#553). Few of
their values are rational, so each takes a precision, in bits, and
gives a `BigRat` that near.

```swift
#import <BigNum>

let main():int32 {
    println(sqrt(BigRat(2), 64))                 // (26087635650665564425n/18446744073709551616n)
    println(BigRat.pi(8), " ", exp(BigRat(1), 8)) // (201n/64n) (87n/32n)
    let x = BigRat(1, 3)
    println(x.sin(16), " ", sin(x) == sin(x, 128)) // (21443n/65536n) true
    return 0
}
```

- **The precision** is a count of bits after the binary point:
  `f(x, precision)` is a fraction of `2^precision` parts, within one
  part, `2^-precision`, of the true value.
  - It is absolute: `exp(BigRat(100), 0)` is `e^100` to the nearest
    whole number, 44 digits, and a value below `2^-precision` is 0.
  - With none written it is `BigRat.precision`, 128 bits, some 38
    decimal digits; one below 0 is 0.
  - A result prints in lowest terms, so its denominator is `2^precision`
    or a lesser power of 2.
- **The functions**: `sqrt`, `exp`, `log`, `pow`, `sin`, `cos`, `tan`,
  `asin`, `acos`, `atan`, `atan2`, `sinh`, `cosh`, `tanh`, `asinh`,
  `acosh`, `atanh`, each a method too, `x.exp()`, `x.exp(64)`; and
  `BigRat.pi(precision)`, `BigRat.pi()`.
  - `pow(x, y)` of a whole `y` is the power itself, rounded, of a
    negative `x` too; else `x` is above 0.
- **An infinity and a NaN** come where a float's function gives one:
  `log(BigRat(0))` is `(-1n/0n)`, `sqrt(BigRat(-1))` is `(0n/0n)`,
  `atan` of an infinity is half of pi.
  - `exp` of `2^32` and more is an infinity: its value is past
    reckoning.
- **Of a `CBR`** (#554) they are the same, each part within
  `2^-precision` of the true value's: `sqrt`, `exp`, `log`, `pow`,
  `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh` and their inverses give a
  `CBR`, `abs` and `arg` a `BigRat`; each a method too.
  - `exp(CBR(BigRat(0), BigRat.pi(200)), 64)` is
    `((-1n/1n)+(0n/1n).i)`, Euler's, to 64 bits.
  - `pow(z, w)` of a whole real `w` is the power itself, rounded:
    `pow(CBR(1, 1), CBR(128), 0)` is `2^64`; a `BigRat` may be on
    either side.
  - The inverses take their principal values, with C99's branch cuts,
    as `cf64`'s. A rational has no negative zero, so a point on a cut is
    on the side a float's `+0` is: `sqrt(CBR(-4))` is `2i`, and
    `asin(CBR(2))` has a positive imaginary part.
  - A part that is an infinity or a NaN gives NaNs, but where `exp`,
    `log`, `sqrt` and `tanh` have a limit.
- **How**: in `BigInt`s alone, a number as the integer `x * 2^w` of
  some bits more than asked, which the rounding takes off; series,
  after the argument is brought near 0.
  - No float is in it: every system gives the same bits.
  - It is not the fastest way: 16000 bits of each take a fraction of a
    second, a million would take long.

### Functions of a `BigFloat`

math's functions take a `BigFloat` too (#580), and give one of `BigFloat.precision` significant bits, as every BigFloat's
result ([bigfloat.md](bigfloat.md)).

```swift
#import <BigNum>

let main():int32 {
    println(sqrt(BigFloat(2)))                   // 1.4142135623730950488016887242096980785696718753769480731766797379907324784621
    println(exp(BigFloat(1)), " ", BigFloat.pi()) // 2.71828182845904523536028747135266249775724709369995957496696762772407663035355 3.1415926535897932384626433832795028841971693993751058209749445923078164062862
    let x = BigFloat("0.7")
    println(x.sin(16), " ", sin(x) * sin(x) + cos(x) * cos(x))   // 0.6442108154296875 1.0
    println(exp(BigFloat(1000)), " ", exp(BigFloat(-1000)))      // 1.97007111401704699388887935224332312531693798532384578995280299138506385078245e+434 5.0759588975494567652918094795743369193055992828928373618323938454105405429748e-435
    return 0
}
```

- **The functions**: `sqrt`, `exp`, `log`, `pow`, `sin`, `cos`, `tan`,
  `asin`, `acos`, `atan`, `atan2`, `sinh`, `cosh`, `tanh`, `asinh`,
  `acosh`, `atanh`, each a method too, `x.exp()`; and `BigFloat.pi()`.
- **The precision** is a count of significant bits, a float's, where
  a BigRat's function counts bits after the point.
  - With none written it is `BigFloat.precision`, 256 (#834); `f(x,
    precision)` and `x.f(precision)` give another, `exp(x, 512)`,
    `BigFloat.pi(64)`.
  - It is good whatever the size of the result: `exp(BigFloat(1000))`
    has 256 good bits, and so has `exp(BigFloat(-1000))`, where a
    BigRat's 128 bits after the point would be 0.
- **A result is the nearest** `BigFloat` to the true value, or, where
  that is all but midway between two, one of the two.
  - `sqrt`'s is always the nearest, as an `f64`'s.
  - What is whole is itself: `sqrt(BigFloat(9))` is 3,
    `pow(BigFloat(2), BigFloat(10))` 1024.
- **`pow(x, y)`** is `e^(y ln x)` of an `x` above 0; of a negative `x`
  and a whole `y` the power, and of one not whole a NaN.
- **An infinity and a NaN** come where a float's function gives one:
  `log(BigFloat(0))` is `-inf`, `sqrt(BigFloat(-1))` a NaN,
  `atan` of an infinity half of pi, `tanh` of one 1.
  - `exp` is an infinity, or 0, where its exponent is past an `i64`:
    of a number past `6393154322601327829`, or below
    `-6393154322601327829`, `2^63` times ln 2 either way, at any
    precision (#623).
    - Up to there it is a number (#588): `exp(BigFloat("0x1p+62"))`
      is one of `2^6653256548922161245`, and
      `pow(BigFloat(2), BigFloat("0x1.cp+62"))` is
      `2^8070450532247928832`.
    - `sinh` and `cosh` are half of `e^x`, and are had where `e^x`
      itself is past.
- **A number far from 1** is taken as any (#583): no rational is made
  of it, which would be as long as its exponent is large.
  - Near 0 a function is its first term: `cos` and `cosh` of
    `2^-1000000000000` are 1, `sin` and its kin the number itself, and
    `acos` half of pi.
  - Far out it is its limit: `atan` is half of pi, with the number's
    sign, and `asinh` and `acosh` are `ln(2x)`.
  - Out of its domain it is a NaN: `asin`, `acos` and `atanh` past 1,
    `acosh` below it, `log` of a negative number.
  - `atan2(y, x)` is of the quotient: the quotient itself where that
    is far below 1, half of pi where far above, and of two as far as
    any, `atan2(huge, huge)`, a quarter of pi.
  - `pow` beside a 0 or an infinity reads the other's sign and size
    alone: `pow(BigFloat(0), huge)` is 0.
  - A sine, a cosine and a tangent have no limit: of a number of
    `2^67108864` and more they are NaNs, past reckoning, pi not being
    had to as many bits.
- **How**: by a BigRat's function, with as many bits after the point
  as make the bits asked for good, and 8 more.
  - `exp` takes the multiple of `ln 2` out first and `log` the power
    of 2, so no bits are spent on the size; `sinh`, `cosh` and `tanh`
    of 1 and more are of `exp`.
  - `sqrt` is the whole root of the mantissa, shifted.
  - `sin`, `tan`, `asin`, `atan`, `sinh`, `tanh`, `asinh` and `atanh`
    of an `x` so near 0 that its square is below the last bit are `x`.

### Complex numbers of any precision: `CBF`

`CBF` (#581) is a complex number whose parts are `BigFloat`s, as a `cf64`'s are `f64`s, of as many bits as a
program asks.

```swift
#import <BigNum>

let main():int32 {
    let z = CBF(1, 2) / CBF(3, 4)                // or complexBigFloat(1, 2), by the alias
    println(z, " ", z * CBF(3, 4), " ", norm(CBF(3, 4)))   // (0.44+0.08.i) (1.0+2.0.i) 25.0
    println(CBF(1, 1) / 3)                       // (0.333333333333333333333333333333333333333333333333333333333333333333333333333335+0.333333333333333333333333333333333333333333333333333333333333333333333333333335.i)
    let e = BigFloat("0x1p-100")                 // 2^-100: (1 + e)(1 - e) - 1 is -e², exactly
    println((CBF(BigFloat(1) + e, BigFloat(1)) * CBF(BigFloat(1) - e, BigFloat(1))).hex)   // (-0x1p-200+0x1p+1.i)
    let w = CBF("(0.1-0.2.i)")                   // of its text, each part a BigFloat's
    println(w, " ", w.dec, " ", w.round(8), " ", cf64(w), " ", CBF(1) / CBF(0))   // (0.1-0.2.i) (+0.1-0.2.i) (0.10009765625-0.2001953125.i) (0.10000000000000001-0.20000000000000001.i) (inf+0.0.i)
    println(complexBigFloat(1, 2) == CBF(1, 2), " ", CBF(cf64(0.5, 0.25)), " ", CBR(CBF(1, 2) / 4))   // true (0.5+0.25.i) ((1n/4n)+(1n/2n).i)
    return 0
}
```

- **The type**: `CBF`, with `real` and `imag` of `BigFloat`, a struct;
  `complexBigFloat` is its alias, as `complexBigRat` is `CBR`'s.
  - It is `<BigNum>`'s (#590); it was an overlay's before,
    `modules/math+BigFloat.k`, read where `<math>` and `<BigFloat>` were
    both imported ([modules.md](modules.md)).
- **Making one**: `CBF(re, im)` and `CBF(re)` of BigFloats, of BigInts,
  of `i64`s or of `f64`s, and `(CBF){re, im}` of two BigFloats.
  - Two BigFloats are kept as they are; a part of another kind is a
    `BigFloat` of it, so `CBF(0.1, 0.2)` has an `f64`'s tenth and
    `CBF(BigFloat("0.1"), BigFloat("0.2"))` the nearest to a tenth.
  - Both parts are of one kind: `CBF(1.5, 2.0)`, and `CBF(1.5, 2)` is
    an error that says to convert one.
  - `CBF(z)` of a `cf64` and of a `CBR` has the nearest to each part,
    and `CBF(z, precision)` at a precision.
- **`+`, `-`, `*`, `/`**, prefix `-`, `==` and `!=`, of two, or with a
  `BigFloat`, a `BigInt` or an `i64` on either side.
  - Each part of a result is the exact one's, rounded once to
    `BigFloat.precision` bits: the nearest, and of two as near the even
    one, as a BigFloat's result.
    - So `z * w` is `CBF(CBR(z) * CBR(w))`, and `z / w` likewise.
    - Nothing is lost where products all but cancel: with `e` of
      `2^-100`, `CBF(1 + e, 1) * CBF(1 - e, 1)` has a real part of
      `-0x1p-200`, where `(1 + e) * (1 - e) - 1` of BigFloats is 0.
    - Parts as far apart as any are no more work: of `2^1000000000000`
      and 1 a product takes no longer.
  - A `BigInt` or an `i64` is a `BigFloat` of it first, as with a
    BigFloat.
  - An infinity and a NaN in a part are as a `CBR`'s, above.
    - `z / 0` is infinite, a part that is 0 staying 0: `CBF(1) /
      CBF(0)` is `(inf+0.0.i)`, and `CBF(0) / CBF(0)` NaNs, which equal
      nothing.
    - By an infinity it is 0; times a real or an imaginary one it is
      scaled, `CBF(1) * CBF(inf, 0)` is `(inf+0.0.i)`.
- **`conj(z)`** and **`norm(z)`**, each a method too: `norm` is `real²
  + imag²`, a `BigFloat`, the sum exactly, rounded once.
  - `z.i` is `z` times `i`, and `x.i` of a `BigFloat` `CBF(0, x)`.
- **`z.round(precision)`** is `z` with each part at that many bits,
  and `z.round(precision, rule)` by a rule, as `x.round` of a BigFloat.
- **Back**: `CBR(z)` is its value exactly, and `cf64(z)` the nearest
  `cf64`.
- **Its text** is laid out as a `cf64`'s: `(0.1-0.2.i)`, each part a
  BigFloat's text, the fewest digits that read back, the imaginary
  part's sign joining the two.
  - `print`, a template and `.cstr` give it, and `.string` a String;
    a struct's member, an Optional's value and an element show it.
  - `z.dec` has the real part's sign too, `(+0.1-0.2.i)`, and `z.hex`
    is of the parts' `.hex`, `(+0x1.8p0-0x1p+1.i)`, its value exactly.
- **From text**: `CBF(text)` reads what `print` writes, and `z.dec`'s
  and `z.hex`'s, so `CBF(&z.string)` is `z`; `CBF(text, precision)` has
  each part at a precision.
  - As a `cf64`'s text is read: with the parentheses or with none, a
    part alone, `1.5` or `2.0.i`, the other 0, spaces about the sign
    that joins, and `{real: 0.1, imag: -0.2}`.
  - A part is a decimal, `1.5e-05`, a hex float, `inf` or `nan`, with a
    sign or none.
  - Text that is none is an error, and gives a NaN in both parts:
    `CBF("x")`, `CBF("(1+2)")`.
- **math's functions** take a `CBF` too, below.

### Functions of a `CBF`

math's functions take a `CBF` (#582), as they take a `cf64` and a
`CBR`, and give each part to `BigFloat.precision` significant bits.

```swift
#import <BigNum>

let main():int32 {
    let z = CBF(1, 2)
    println(exp(z))                              // (-1.13120438375681363843125525551079471062886799582652575021772191041650191661023+2.4717266720048189276169308935516645327361903692410081842007588352778396608113.i)
    println(sqrt(CBF(-9)), " ", sqrt(CBF(3, 4)), " ", abs(CBF(3, 4)), " ", log(CBF(-1)))   // (0.0+3.0.i) (2.0+1.0.i) 5.0 (0.0+3.1415926535897932384626433832795028841971693993751058209749445923078164062862.i)
    println(z.exp(16), " ", z.abs(16), " ", z.arg(16))   // (-1.131195068359375+2.47174072265625.i) 2.236083984375 1.107147216796875
    println(pow(CBF(-4), BigFloat("0.5")), " ", pow(CBF(0, 1), CBF(2)), " ", asin(CBF(2)))   // (0.0+2.0.i) (-1.0+0.0.i) (1.5707963267948966192313216916397514420985846996875529104874722961539082031431+1.31695789692481670862504634730796844402698197146751647976847225692046018541645.i)
    println(exp(CBF(BigFloat(1), BigFloat("1e-300"))))   // (2.71828182845904523536028747135266249775724709369995957496696762772407663035355+2.71828182845904523536028747135266249775724709369995957496696762772407663035355e-300.i)
    return 0
}
```

- **The functions**: `abs` and `arg`, each a `BigFloat`; `sqrt`,
  `exp`, `log`, `pow`, `sin`, `cos`, `tan`, `sinh`, `cosh`, `tanh`,
  `asin`, `acos`, `atan`, `asinh`, `acosh` and `atanh`, each a `CBF`;
  each a method too, `z.exp()`.
  - `pow(z, w)` takes a `CBF` and a `CBF`, or a `BigFloat` on either
    side.
- **The precision** is a count of significant bits, of each part.
  - With none written it is `BigFloat.precision`, 256 (#834); `f(z,
    precision)` and `z.f(precision)` give another, `exp(z, 512)`.
  - Each part has its bits whatever its size, and however far below
    the other part it is: `exp(CBF(1, 1e-300))` has an imaginary part
    of 256 good bits, and so have the parts of `exp(CBF(-1000000,
    1))`.
- **A part of a result is the nearest** `BigFloat` to the true
  value's, or, where that is all but midway between two, one of the
  two, as a BigFloat's function.
  - `abs` is always the nearest, and so is `sqrt` of a real number.
- **A part that is 0 is exactly 0**: `exp` of a real number is real,
  `sqrt(CBF(-9))` is `(0.0+3.0.i)`, and `pow(CBF(-4), BigFloat("0.5"))`
  `(0.0+2.0.i)`, where a `cf64`'s has a real part of `1.2e-16`.
  - Of a real number, where the function of a real number is one, it
    is a BigFloat's: `sin(CBF(x)).real` is `sin(x)`.
  - The value of pi is rounded: `exp(CBF(0, pi))` has an imaginary
    part of `1.9e-39`, pi's own error.
- **The inverses** take their principal values, with C99's branch
  cuts, and a point on a cut is on the side a float's `+0` is, as a
  `CBR`'s: `asin(CBF(2))` has an imaginary part above 0.
- **`pow(z, w)`** is the power itself, exactly, rounded, of a whole
  real `w`, 65536 at the most; a BigFloat's of a real `z` above 0 and
  a real `w`; else `e^(w log z)`.
  - It is of any size: `pow(CBF(10), CBF(1000000000, 1))` is a number
    of `2^3321928094`.
  - 0 to a `w` and a `z` to 0 are a `CBR`'s: `pow(CBF(0), CBF(0))` is
    1.
    - No more is read of the other than the signs of its parts.
  - A part is 0 exactly where the angle is a whole number of quarter
    turns: of a `z` on an axis, and of one on a diagonal with an even
    whole `w`, however large.
    - `pow(CBF(1, 1), CBF(131072))` is `2^65536`, and its imaginary
      part 0.
- **An infinity and a NaN** in a part give what a `CBR`'s function
  gives: `exp(CBF(inf))` is `(inf+0.0.i)`, `log(CBF(0))`
  `(-inf+0.0.i)`, and `sin` of an infinity NaNs.
- **A part past reckoning**, `2^67108864` and more in size or below
  `2^-67108864`, gives NaNs in both parts of the inverses: a rational
  of it is too long to make.
  - `abs` and `sqrt` take any.
    - Of any exponent too (#587): the norm's is twice a part's, and
      is not held where it is past an `i64`'s.
      - With `top` of `2^9000000000000000000`, `abs(CBF(top, top))` is
        the root of 2 times `top`, and `sqrt(CBF(top, 1))` has a real
        part of `2^4500000000000000000`.
  - `log`, `arg` and `pow` take any too (#586).
    - `arg`, and the imaginary part of `log`, is a BigFloat's `atan2`;
      the real part is half the log of the norm, whose exponent may be
      past an `i64`'s.
      - With `tiny` of `2^-1000000000000`, `log(CBF(1, tiny))` is
        `tiny^2 / 2 + tiny i`.
    - `pow` keeps the angle of `z` as quarter turns and what is left
      of them, so beside an axis each part's bits are good:
      `pow(CBF(tiny, 1), CBF(3))` is `-3 tiny - i`.
    - A whole power is the power itself where the parts of `z` are no
      further apart than `2^67108864`: with `huge` of
      `2^1000000000000`, `pow(CBF(huge, huge), CBF(2))` is
      `2 huge^2 i`.
    - A `w` near 0 makes 1 and `w log z`: `pow(CBF(1, 1), CBF(tiny))`
      is `1 + tiny pi / 4 i`.
    - A `w` far out makes an infinity or 0, and NaNs where the angle
      is past reckoning: `pow(CBF(1, 2), CBF(-huge))` is
      `(0.0+0.0.i)`, and `pow(CBF(1, 2), CBF(huge))` `(nan+nan.i)`.
      - But `pow(CBF(1, tiny), CBF(huge))` is `e^i`, the two being 1
        over each other.
      - Past reckoning is what would take 1048576 bits more than are
        asked.
  - `exp`, the sines, the cosines and the tangents take any too
    (#585): they are made of a BigFloat's functions, which do (#583),
    and of no rational.
    - Near 0 a function is its first term: with `tiny` of
      `2^-1000000000000`, `exp(CBF(1, tiny))` is `e + e tiny i`, and
      `sin(CBF(tiny, 1))` `tiny cosh 1 + i sinh 1`.
    - Far out `e^x` is an infinity or 0, and `sinh` and `cosh`
      infinities, each part with its other factor's sign:
      `exp(CBF(huge, 2))` is `(-inf+inf.i)`, and `exp(CBF(-huge, 2))`
      `(0.0+0.0.i)`.
      - A part is `e^x` times a cosine or a sine, and it is the
        product that is tried against the exponents there are (#589).
        - Where `e^x` is past any exponent and the sine brings it
          back, the part is a number: with `tiny` of
          `2^-4000000000000000000`,
          `exp(CBF(7000000000000000000, tiny))` has an imaginary part
          of `2^6098865286222743851`, beside a real part that is an
          infinity.
        - Beside the least number a part is 0 where `e^x` is 0 to
          the bits asked: `exp(CBF(-6393154322601327735, 1))` is a
          number in both parts.
        - `sinh`, `cosh`, `sin`, `cos`, `tanh`, `tan` and `pow` are so
          too.
        - An `x` of `2^64` and more is past any exponent whatever the
          sine.
    - An angle of `2^67108864` and more has no sine, and a part it is
      in is a NaN: `exp(CBF(1, huge))` is `(nan+nan.i)`.
      - But where its other factor is 0: `sinh(CBF(0, huge))` is
        `(0.0+nan.i)`, and `tanh(CBF(huge, huge))` `(1.0+0.0.i)`.
- **How**: `exp`, the sines, the cosines and `tanh` are products and
  quotients of a BigFloat's functions, which lose nothing.
  - `e^x` is kept with its exponent in full, and a part is its
    product with the cosine, rounded once.
  - `sqrt` and `log` are of the norm, exactly; `pow` is `exp` of `w`
    times `log`, with as many more bits as a part of it is small.
    - `sqrt` is of `z` over `4^k`, whose greater part is near 1, times
      `2^k`.
    - The whole quarter turns that `w` makes of the angle are taken
      out of it exactly, and the sine and the cosine are of what is
      left.
  - The inverses are a `CBR`'s, with as many bits after the point as
    make each part's bits good.

### Gaussian integers of any size: `CBI`

`CBI` (#820) is a complex number of two `BigInt`s
([bigint.md](bigint.md)), as math's `ci64` is of two `i64`s
([complex.md](complex.md)): every result is exact.

```swift
#import <BigNum>

let main():int32 {
    let z = CBI(3, -4)                           // or 3n - 4n.i
    println(z, " ", z * z, " ", z ** 20)         // (3n-4n.i) (-7n-24n.i) (91004468168113n+28515500892816n.i)
    println(CBI(7, 3) / CBI(2, -1), " ", CBI(7, 3) % CBI(2, -1))   // (2n+2n.i) (1n+1n.i)
    println(gcd(CBI(4, 7), CBI(1, -8)), " ", z.norm(), " ", z.conj())   // (3n+2n.i) 25n (3n+4n.i)
    return 0
}
```

- **The type**: `CBI`, a struct with `real` and `imag` of `BigInt`;
  `complexBigInt` is its alias. It owns its parts, as a `CBR` does.
- **Making one**: `CBI(re, im)` and `CBI(re)`, of `BigInt`s or of
  `i64`s; `CBI(z)` of a `ci64` and of a `ci128` (#830).
  - `n.i` of a `BigInt` is `CBI(0, n)`: `4n.i`, `3n - 4n.i`.
  - Of a `CBI`: `ci128(z)`, each part the nearest `i128` (#830);
    `ci64(z)`, each part the nearest `i64`, its limit past
    its range; `CBR(z)`, the same number; `cf64(z)`, the nearest.
- **Operators**: `+`, `-`, `*`, `/`, `%` and unary `-`, with a `CBI`, a
  `BigInt` or an `i64` on either side; `==` and `!=`; `+=` and its
  kin.
  - `a / b` is cut toward zero in each part, as a `BigInt`'s quotient
    is: `CBI(7) / CBI(2)` is `(3n+0n.i)`, `CBI(-7) / CBI(2)`
    `(-3n+0n.i)`.
  - `a % b` is `a - a / b * b`, what the quotient leaves.
    - Its norm may be greater than `b`'s, less than twice it: it is
      no remainder of Euclid's, which `gcd` takes.
  - By 0 each is a `BigInt`'s division by zero, which ends the program.
  - A `CBI` and a `ci64` do not mix, nor a `CBI` and a `CBR`: convert
    one. It has no `<`.
- **`gcd(a, b)`**, also `a.gcd(b)`: the greatest common divisor,
  Euclid's, each step by the nearest quotient.
  - It is the one of `real > 0` and `imag >= 0` among the four that
    differ by a unit, as a `ci64`'s is; `gcd` of two zeros is 0.
- **`z ** n`**, `pow(z, n)` and `z.pow(n)`: `z` to an `i64`, by
  squaring.
  - `n` is 0 or more: a negative one ends the program with a message.
- **Parts**: `conj(z)`, and `norm(z)`, `real² + imag²`, a `BigInt`;
  each a method too, and `z.i` is `z` times `i`.
  - Its magnitude and its angle are a `CBR`'s: `abs(CBR(z))`.
  - `z.isGaussianPrime` comes with `#import <GaussianPrime>` (#831):
    [prime.md](prime.md).
- **Its text**: `println` shows `CBI(3, -4)` as `(3n-4n.i)`, each part
  a `BigInt`'s text, both always; so do `${z}`, `z.string` and
  `z.cstr`.
  - It pastes back as the number: `3n-4n.i` is `3n` less `4n.i`.
  - `z.hex`, `z.oct` and `z.bin` are its parts' texts in that base:
    `(+0x3n-0x4n.i)`.
  - `CBI(text)` reads each: `(3n-4n.i)`, `{real: 3n, imag: -4n}`, with
    spaces about, or a part alone, `3n`, `4n.i`; a part with its `n`
    or with none.
    - `CBI(text, base)` reads digits of the base, 2 to 36: `CBI(z.hex,
      16)` is `z`.
    - Text that is none is 0, as a `BigInt`'s is.
    - `ci64(text)` reads a `CBI`'s text too, the `n` passed.

## Where it lives

A module, modules/BigNum.k, built by `make` into a header and a
library, modules/BigNum.kh and `libkBigNum` (#599), as `Rational` is;
see [modules.md](modules.md).

- **It was a source** compiled with each program that imported it,
  some 3700 lines: such a program took 4 seconds to build, and takes
  a quarter of one.
  - `libkBigNum` is linked before `libkRational`, which it uses,
    whichever a program imports first.

- **Three files before #590**, which are its three parts, in the
  order one uses another:
  - `math+Rational.k`, an overlay (#551), read where `<math>` and
    `<Rational>` were both imported: `CBR`, and math's functions of a
    `BigRat` and of a `CBR`.
  - `BigFloat.k`, `#import <BigFloat>`: the type.
  - `math+BigFloat.k`, an overlay (#580), read where `<math>` and
    `<BigFloat>` were both imported: math's functions of a
    `BigFloat`, `CBF`, and its functions.
- **Overlays** are read as before ([modules.md](modules.md)); Kelvin's
  own modules have none now.
- **kc** builds a program that imports the module too, and it prints
  what kelvinc's build prints.

## Functions

Of a `BigRat` and a `CBR` (#552 to #554):

<!-- fragment -->
```swift
CBR(real:BigRat, imag:BigRat):CBR, CBR(real:BigRat):CBR                    // and of BigInts, and of i64s
cf64(z:CBR):cf64, conj(z:CBR):CBR, norm(z:CBR):BigRat
CBR(text:cstr):CBR, CBR(text:cstr, base:int64):CBR                         // and of a String by reference (#569)
sin(x:BigRat):BigRat, sin(x:BigRat, precision:int64):BigRat                // and so for each function of a BigRat (#553)
sin(z:CBR):CBR, sin(z:CBR, precision:int64):CBR                            // and of a CBR (#554)
abs(z:CBR):BigRat, abs(z:CBR, precision:int64):BigRat, arg(z:CBR):BigRat, arg(z:CBR, precision:int64):BigRat
pow(z:CBR, w:CBR):CBR, pow(z:CBR, x:BigRat):CBR, pow(x:BigRat, w:CBR):CBR   // each with a precision too
pow(x:BigRat, y:BigRat):BigRat, pow(x:BigRat, y:BigRat, precision:int64):BigRat
atan2(y:BigRat, x:BigRat):BigRat, atan2(y:BigRat, x:BigRat, precision:int64):BigRat
```

Of a `BigFloat` and a `CBF` (#580 to #582):

<!-- fragment -->
```swift
CBF(real:BigFloat, imag:BigFloat):CBF, CBF(real:BigFloat):CBF              // and of BigInts, of i64s and of f64s
CBF(z:cf64):CBF, CBF(z:CBR):CBF, CBF(z:cf64, precision:int64):CBF, CBF(z:CBR, precision:int64):CBF
CBR(z:CBF):CBR, cf64(z:CBF):cf64, conj(z:CBF):CBF, norm(z:CBF):BigFloat
CBF(text:cstr):CBF, CBF(text:cstr, precision:int64):CBF                    // and of a String by reference
sin(z:CBF):CBF, sin(z:CBF, precision:int64):CBF                            // and so for each function of a CBF (#582)
abs(z:CBF):BigFloat, abs(z:CBF, precision:int64):BigFloat, arg(z:CBF):BigFloat, arg(z:CBF, precision:int64):BigFloat
pow(z:CBF, w:CBF):CBF, pow(z:CBF, x:BigFloat):CBF, pow(x:BigFloat, w:CBF):CBF   // each with a precision too
sin(x:BigFloat):BigFloat, sin(x:BigFloat, precision:int64):BigFloat        // and so for each function of a BigFloat
pow(x:BigFloat, y:BigFloat):BigFloat, pow(x:BigFloat, y:BigFloat, precision:int64):BigFloat
atan2(y:BigFloat, x:BigFloat):BigFloat, atan2(y:BigFloat, x:BigFloat, precision:int64):BigFloat
```

Of a `cf128` (#833), the prelude's complex number of two `f128`s
([complex.md](complex.md)):

<!-- fragment -->
```swift
exp(z:cf128):cf128, log(z:cf128):cf128, sqrt(z:cf128):cf128, sin(z:cf128):cf128   // and so for each function of a CBF
pow(z:cf128, w:cf128):cf128, pow(z:cf128, x:float128):cf128, pow(x:float128, w:cf128):cf128, arg(z:cf128):float128
CBF(z:cf128):CBF, cf128(z:CBF):cf128, cf128(z:cf64):cf128, cf64(z:cf128):cf64
```

Of a `CBI` (#820):

<!-- fragment -->
```swift
CBI(real:BigInt, imag:BigInt):CBI, CBI(real:BigInt):CBI, CBI(z:ci64):CBI   // and of i64s
ci64(z:CBI):ci64, ci128(z:CBI):ci128, CBI(z:ci128):CBI, CBR(z:CBI):CBR, cf64(z:CBI):cf64
CBI(text:cstr):CBI, CBI(text:cstr, base:int64):CBI                         // and of a String by reference
conj(z:CBI):CBI, norm(z:CBI):BigInt, gcd(a:CBI, b:CBI):CBI, pow(z:CBI, n:int64):CBI
```

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| `BigFloat` | all of [bigfloat.md](bigfloat.md)'s | the type: its making, arithmetic, rounding and text |
| `BigRat` | all of [rational.md](rational.md)'s | by `<Rational>`, which it imports |
| `CBR` (#552) | `.real`, `.imag` | the parts, fields, each a `BigRat` |
| | `+`, `-`, `*`, `/`, prefix `-` and `+`, `==`, `!=` | exact, of two, or with a `BigRat`, a `BigInt` or an `i64` on either side; `z / 0` is infinite, a part that is 0 staying 0, `((1n/0n)+(0n/1n).i)` (#571); by a real or an imaginary `CBR` it is part by part (#572), and times one (#573); an infinite part by a negative number has the quotient's sign (#574) |
| | `.conj()` | the conjugate, a `CBR` |
| | `.norm()` | `real² + imag²`, a `BigRat` |
| | `.i` | `z` times `i` |
| | `.string`, `${z}`, `println(z)` | `((1n/2n)+(-1n/3n).i)`: each part a `BigRat`'s text, a `+` between them; a `String`, shown whole (#570) |
| | `.cstr` | the same text, a `cstr`, cut at 256 bytes |
| | `.hex`, `.oct`, `.bin` | `((+0x1n/0x2n)+(-0x1n/0x3n).i)` and its kin, a `String` (#559) |
| | `CBR(text)`, `CBR(text, base)` | of its text: `((1n/2n)+(-1n/3n).i)`, `{real: (1n/2n), imag: (-1n/3n)}`, `z.hex` with 16, or a part alone; text that is none is a NaN in both parts (#569) |
| | `.abs()`, `.arg()`, `.abs(p)`, `.arg(p)` | to 128 bits, or within `2^-p`, a `BigRat` (#554) |
| | `.sqrt()`, `.exp()`, `.log()`, `.sin()`, ..., `.atanh()` | the function to 128 bits, a `CBR` (#554) |
| | `.sqrt(p)`, `.exp(p)`, ..., `.pow(w)`, `.pow(w, p)` | the same, each part within `2^-p` |
| `BigRat` (#552) | `.i` | `CBR(0, r)`: the value rotated a quarter turn |
| `BigRat` (#553) | `.sqrt()`, `.exp()`, `.log()`, `.sin()`, ..., `.atanh()` | the function to `BigRat.precision`, 128 bits, a `BigRat` |
| | `.sqrt(p)`, `.exp(p)`, `.sin(p)`, ... | the same within `2^-p` |
| | `.pow(y)`, `.pow(y, p)`, `.atan2(x)`, `.atan2(x, p)` | the two-argument ones |
| `BigRat.` | `.pi()`, `.pi(p)` | pi to 128 bits, or within `2^-p` |
| `BigFloat` (#580) | `.sqrt()`, `.exp()`, `.log()`, `.sin()`, ..., `.atanh()` | the function to `BigFloat.precision` significant bits, 256, a `BigFloat` |
| | `.sqrt(p)`, `.exp(p)`, `.sin(p)`, ... | the same to `p` significant bits |
| | `.pow(y)`, `.pow(y, p)`, `.atan2(x)`, `.atan2(x, p)` | the two-argument ones |
| `BigFloat.` | `.pi()`, `.pi(p)` | pi to `BigFloat.precision` bits, or to `p` |
| | `.precision` | 256, the precision where none is written (#834; it was 128) |
| `CBF` (#581) | `.real`, `.imag` | the parts, fields, each a `BigFloat` |
| | `+`, `-`, `*`, `/`, prefix `-`, `==`, `!=` | each part the exact one's, rounded once to `BigFloat.precision` bits; of two, or with a `BigFloat`, a `BigInt` or an `i64` on either side; `z / 0` is infinite, a part that is 0 staying 0, `(inf+0.0.i)` |
| | `.conj()` | the conjugate, a `CBF` |
| | `.norm()` | `real² + imag²`, a `BigFloat`, rounded once |
| | `.i` | `z` times `i` |
| | `.round(precision)`, `.round(precision, rule)` | each part at `precision` bits, to the nearest and the even one, or by a rule |
| | `.string`, `${z}`, `println(z)` | `(0.1-0.2.i)`: each part a `BigFloat`'s text, the imaginary part's sign joining them; a `String` |
| | `.cstr` | the same text, a `cstr` |
| | `.dec`, `.hex` | `(+0.1-0.2.i)` and `(+0x1.8p0-0x1p+1.i)`, exact: its parts' texts and `.i`, a `String` |
| | `CBF(text)`, `CBF(text, precision)` | of its text: `(0.1-0.2.i)`, `z.dec`, `z.hex`, `{real: 0.1, imag: -0.2}`, or a part alone, `1.5`, `2.0.i`; a `cstr` or a `String` by reference; text that is none is a NaN in both parts |
| | `CBF(z)`, `CBF(z, precision)` | of a `cf64` or a `CBR`: each part the nearest |
| | `.abs()`, `.arg()`, `.abs(p)`, `.arg(p)` | to `BigFloat.precision` significant bits, or to `p`, a `BigFloat` (#582) |
| | `.sqrt()`, `.exp()`, `.log()`, `.sin()`, ..., `.atanh()` | the function, each part to `BigFloat.precision` significant bits, a `CBF` (#582) |
| | `.sqrt(p)`, `.exp(p)`, ..., `.pow(w)`, `.pow(w, p)` | the same, each part to `p` significant bits |
| `CBR`, `cf64` | `CBR(z)`, `cf64(z)` | of a `CBF`: its value exactly, and the nearest `cf64` |
| `BigFloat` (#581) | `.i` | `CBF(0, x)`: the value rotated a quarter turn |
| `CBI` (#820) | `.real`, `.imag` | the parts, fields, each a `BigInt` |
| | `+`, `-`, `*`, prefix `-`, `==`, `!=` | exact, of two, or with a `BigInt` or an `i64` on either side |
| | `z / w`, `z % w` | the quotient, cut toward zero in each part, and what it leaves; by 0 a `BigInt`'s division by zero |
| | `.conj()`, `.gcd(w)`, `.pow(n)`, `.i` | a `CBI`: the conjugate, the greatest common divisor, `z` to an `i64` of 0 or more, `z` times `i` |
| | `z ** n` | `pow(z, n)` |
| | `.norm()` | `real² + imag²`, a `BigInt` |
| | `.string`, `${z}`, `println(z)`, `.cstr` | `(3n-4n.i)`: each part a `BigInt`'s text, both always |
| | `.hex`, `.oct`, `.bin` | `(+0x3n-0x4n.i)` and its kin, a `String` |
| | `CBI(text)`, `CBI(text, base)` | of its text, digits of the base, a part with its `n` or none; 0 of text that is none |
| | `ci64(z)`, `CBR(z)`, `cf64(z)` | of a `CBI`: each part the nearest `i64`, the same number, the nearest `cf64` |
| | `.isGaussianPrime` | with `#import <GaussianPrime>`, whether it is a Gaussian prime, a `bool` ([prime.md](prime.md), #831) |
| `BigInt` (#820) | `.i` | `CBI(0, n)`: the value rotated a quarter turn |

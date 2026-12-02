# Math: `math.h`, of the prelude

The functions of C's `math.h` for `f64` and `f32`, and their constants, with no import. Its complex numbers, `cf64`, `cf32` and `ci64`, are [complex.md](complex.md)'s; an `f128`'s, every one of them too, are its own ([floatingpoint.md](floatingpoint.md#f128-ieee-754s-binary128)); of a number of any size the functions are `<BigNum>`'s: [bignum.md](bignum.md).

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
The three are described in [complex.md](complex.md).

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

### Complex numbers

`cf64` and `cf32`, complex numbers of floats, and `ci64`, a Gaussian
integer, are this module's too: [complex.md](complex.md) describes
them since #829. They were described here before.

- math's functions take them: `exp(z)`, `sin(z)`, `pow(z, w)` of a
  `cf64` and of a `cf32`.
- `x.i` of an `f64`, an `f32` and an `i64` makes one.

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
| `i64` | `.i` | a `ci64`: `ci64(0, n)`, as `4.i` (#819) |
| `cf64`, `cf32`, `ci64` | all of [complex.md](complex.md)'s | the complex numbers' own: parts, operators, text |

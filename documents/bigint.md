# BigInt: integers of any size, of the prelude

`BigInt` holds an integer of any size, as Python's `int` and JS's `BigInt` do, with Kelvin's operators on it.

## Synopsis

```swift
let factorial(n:i64):BigInt {
    var f = BigInt(1)
    for i in 2...n { f *= i }
    return f
}

let main():int32 {
    let f = factorial(30)
    println(f, " ", f.hex)                         // 265252859812191058636308480000000n +0xd13f6370f96865df5dd54000000n
    let big = 1n << 100                            // 123n, a literal (#508)
    var n = BigInt("123456789012345678901234567890")
    println(big, " ", n % 97, " ", -n / 7, " ", n > big)   // 1267650600228229401496703205376n 52n -17636684144620811271604938270n false
    println(BigInt(-7) / 2, " ", BigInt(-7) % 2, " ", BigInt(-6) & 0xff, " ", ~BigInt(0))   // -3n -1n 250n -1n
    n.bits[200] = true                             // its bit 200, set where it is (#531)
    println(n.bits[200], " ", 5n.bits, " ", BigInt(5n.bits))   // true [true, false, true, false] 5n
    return 0
}
```

## Description

`BigInt` (#507) is the prelude's, as `RegExp` is (#504): a program that
names it has it, with no import.

- **It is an owner,** as a `String` is: a variable holds it and its
  block frees it.
  - `=` does not copy one; `b.copy()` does, and passing one by value
    moves it (O5, [ownership.md](ownership.md)).
  - An operator is lent its operands (#501), so `a * a + b` leaves `a`
    and `b`.
- **Making one:**
  - **`123n`** is a literal (#508), as JS writes one: an integer's digits
    and an `n`, decimal, `0x` hex, `0o` octal (#561) or `0b` binary,
    `0xffn`, `0o17n`, `0b101n`.
    - It is `BigInt("123", 10)`, so a literal of any length is whole:
      `123456789012345678901234567890n`.
    - A leading `0`, C's octal, is an error, as in JS: `017n`. `0o17n`
      is the octal one.
    - `-5n` is `-` of `5n`.
    - A `_` among its digits is left out (#671), as an integer's is:
      `1_000_000n`, `0xffff_ffffn`; `BigInt("1_000")` is 1, as text is
      read as before.
  - `BigInt(n)` of any integer, an `i64` or a `u64`.
  - `BigInt(text)` of a `cstr` or a `String` by reference, `BigInt(&s)`,
    and `BigInt(text, base)` with a base from 2 to 36.
  - The text is read as `i64(s)` reads it, `strtol`'s way: leading
    spaces, a sign, a `0x` before base 16's digits, `0o` before 8's and
    `0b` before 2's, then the longest run of digits; `0` where there are
    none, `BigInt("12x")` is 12, and `BigInt("123n")` 123n.
  - `BigInt(bools)` of a `[bool]`, its bits (#531); see
    [Bits](#bits-bits) below.
- **Operators,** with C's precedence:
  - `+ - * / %`, with `/` truncated toward zero and `%` of the
    dividend's sign, as Kelvin's integers are: `BigInt(-7) / 2` is -3,
    `BigInt(-7) % 2` is -1.
  - `== != < <= > >=`.
  - `& | ~` and `~` of one, as if in two's complement of any width:
    `BigInt(-6) & 0xff` is 250, `~BigInt(0)` is -1.
  - `<<` and `>>` by an `i64`; `>>` keeps the sign, rounding down, and a
    negative count shifts the other way.
  - Unary `-`; and `x op= y`, which is `x = x op y`.
  - **`+=` and `-=`** of a BigInt or an `i64`, and **`*=`** of an
    `i64`, change `x` in place (#518), in the limbs it holds: `s += i`
    in a loop makes no new BigInt.
  - An `i64` may be on either side: `b + 1`, `1 + b`, `b == 0`,
    `b & 0xff`.
- **Division by zero** ends the program, as a failed check does (#174):
  `kelvin: division of a BigInt by zero`, status 1.
- **Bits** (#531) are `b.bits`, `b.bits[n]` and `BigInt(bools)`, as an
  integer's are; see [Bits](#bits-bits) below.
- **Text** is the literal, `123n`, `-5n`, `0n` (#509), so that it reads
  back as the value: `BigInt($`${b}`)` is `b`, the reader stopping at
  the `n`.
  - `print`, `println`, `$`${b}``, `.cstr` and a value that holds one,
    `[1n, -2n]`, all show it, by `b.string` (#506); `` `${b}` `` and
    `.cstr` cut it at 256 bytes, as a String value's.
  - `b.hex`, `b.oct` and `b.bin` are the literal in base 16, 8 and 2,
    signed as Kelvin's signed integers are, `+0xffn`, `-0o17n`,
    `+0b101n`; `BigInt(b.hex, 16)` reads it back, as `i64(s, 16)` does
    `0x`, and base 8 `0o` and base 2 `0b`.
    - Each pastes back as the value: `+0xffn` is `255n`, the prefix `+`
      of a `BigInt` being its value (#563).
    - `+b` of a variable is a new `BigInt` of its value, as `-b` is and
      as `b.copy()`, so `let m = +b` leaves `b`.
  - `b.text(base)` is the bare digits in a base from 2 to 36, as JS's
    `b.toString(16)`, its letters lowercase, a `-` before a negative
    one, no prefix and no `n`; another base ends the program.
- **Powers** (#511):
  - `b ** e` of an `i64` or a `BigInt` exponent, 0 or more, as of
    integers; `b.pow(e)` is the same. A negative one ends the program.
  - `pow(b, e, m)` and `b.pow(e, m)` are Python's `pow(b, e, m)`: `b` to
    the `e`, mod `m`, the result of `m`'s sign; a negative `e` raises
    the inverse of `b` mod `m`.
    - Each of `b`, `e` and `m` is a `BigInt` or an `i64`, one at least a
      `BigInt`; they are lent (#510), so `pow(a, 5, m)` leaves `a` and
      `m`.
    - `m` of 0, and an inverse where `b` and `m` share a factor, end the
      program, as of integers.
    - C's `pow(x, y)` of doubles stays beside it, declared (#223).
- **Divisors and roots** (#511): `a.gcd(b)`, 0 or more, and `a.lcm(b)`,
  of a `BigInt` or an `i64`; `a.isqrt()`, the floor of the square root,
  which a negative `a` ends the program of.
- **Numbers out:** `b.i128` is the nearest i128 (#830), and `i128(b)`
  too; `b.i64` and `b.u64` are the nearest i64 and u64,
  as a converter's are (#513): past the range its limit, `i64(1n <<
  1024)` i64's largest, `u64(-5n)` 0; `b.f64` is the nearest double,
  about.
  - `i64(b)`, `u64(b)` and `f64(b)` are the same (#512), as a
    converter of a struct is its attribute of that name.
  - The low 64 bits are `(b & 0xffffffffffffffffn).u64`.
  - `b.exactI64` and `b.exactU64` (#511) are an `i64?` and a `u64?`:
    `some` where `b` fits, else `none`, as Swift's `Int(exactly:)`.
- **A fraction** of two BigInts is a `BigRat`, `1n.over(3n)`, of
  `#import <Rational>` (#540); see [rational.md](rational.md).
- **kc** builds a program that uses it, as kelvinc does (#515), its
  `+=` in place too (#518), and its bits (#531).

### Bits: `.bits`

```swift
let main():int32 {
    var b = 5n
    b.bits[1] = true                          // 7n
    b.bits[0].flip()                          // 6n
    b.bits[100] |= true                       // past its top: b grows
    println(b, " ", b.bits[100], " ", b.bits[500])   // 1267650600228229401496703205382n true false
    let m = -6n
    println(5n.bits, " ", m.bits, " ", m.bits[500])  // [true, false, true, false] [false, true, false, true] true
    println(BigInt(m.bits), " ", BigInt([true, false, true, false]))   // -6n 5n
    return 0
}
```

- **`b.bits[n]`** of a BigInt is its bit `n`, a `bool`, 0 the lowest
  (#531), as an integer's `x.bits[n]` is (#530); see
  [integers.md](integers.md#bits-bits).
  - The bits are two's complement's, of any width, as `&`, `|` and `~`
    have them: past its top, every bit is its sign, `false` of 5n and
    `true` of -6n.
  - It reads the bit where it is: no Array is made.
  - `n` is 0 or more, an integer of 64 bits or fewer, or an enum's
    value: a negative literal is an error, and a negative value ends
    the program.
- **`b.bits[n] = v`** sets it, with `=`, `|=`, `&=` and `~=` (xor), and
  a `bool`, in the var that holds `b`.
  - It is `b | 1n << n` or `b & ~(1n << n)`, in place: past its top `b`
    grows, and its sign stays, so no bit makes -1n positive.
  - A `let`, and a BigInt an expression gives, are errors.
- **`b.bits[n].flip()`** flips bit `n`, as an integer's does.
- **`b.bits`** alone is its bits as bools, an `Array<bool>`, place 0
  first, in the shortest two's complement form: its last bool is its
  sign.
  - 5n is `[true, false, true, false]`, -6n `[false, true, false,
    true]`, 0n `[false]` and -1n `[true]`.
  - It is a copy, a new Array each time: `var bs = b.bits` owns it, and
    changing `bs` leaves `b`.
  - It is walked, counted and printed as any Array is:
    `for bit in b.bits`, `b.bits.count`.
  - It is not set whole: `b.bits = bs` is an error that names
    `b.bits[n] = v` and `b = BigInt(bs)`.
- **`BigInt(bools)`** is the way back: the bools are its bits, place 0
  first, and the last one its sign, so `BigInt(b.bits)` is `b`.
  - It takes an `Array<bool>`, lent, a `[bool]` written,
    `BigInt([true, false, true, false])`, or a fixed array of bools.
  - No bools are 0n.
  - An integer's bools have no sign of their own: `BigInt(u8(200).bits)`
    is -56n, its highest bit read as the sign. A `false` appended makes
    it 200n, and so does `BigInt(u8(200))`.

## Where it lives

`modules/BigInt.k`, written in Kelvin alone, after the algorithms of
swift-bignum: two's complement in little-endian `u64` limbs, the top bit
repeated to the left, kept as short as it can be; zero is no limbs.

- **Its loops** walk the limbs by pointers, `a.at`, unchecked, into a
  result made at its size once (#518); a non-negative operand is read
  where it is, not copied.
- **Multiplication** is the schoolbook one, and Karatsuba's three halves
  where both have 40 limbs or more (#511), as swift-bignum's.
  - A square, `a * a`, takes each product of two limbs once (#518), and
    so do Karatsuba's halves of it.
- **Division** is Knuth's algorithm D, on the magnitudes, with `u128`
  for two limbs.
- **A power** is squared and multiplied, its factors of 2 shifted in at
  the end (#518): `2n ** 100000` is a shift. A modular one is reduced at
  each step.
- **gcd** is Lehmer's (#518): Euclid's steps on the top 62 bits, as long
  as Knuth's test says they are the whole's, then the whole changed by
  them at once, in place.
- **isqrt** is Python's `math.isqrt` (#518): Newton's with its precision
  doubled each step, from the top bits down.
- **Text** is divided and conquered (#518): by the chunk, the largest
  power of the base in a limb, squared and squared, into halves, and
  the small ones by divisions of half a limb.
- `make` builds its header, `modules/BigInt.kh`, and its object with
  `kelvinc --prelude -O -g` (#504, #518), optimized as the runtime is;
  libkelvin holds the object, and a program links it only where it uses
  it.
- kelvinc brings `BigInt.kh` in where a program names `BigInt`; a
  program with a type of its own named `BigInt` keeps it.
  - The prelude's is `Kelvin.BigInt` there (#600), and `123n` its
    literal: see [namespace.md](namespace.md).
- Its helpers are `kv_bi_`, the runtime's names, which a program may not
  write.
- **A bit** (#531) is read and set by them, where the limbs are:
  `b.bits[n]` is `kv_bi_bit`'s, past the top limb the sign's limb, and
  setting one grows the limbs by the sign, then shortens them again.
- **How fast:** `benchmarks/bigint` (#517) races it against GMP, Ruby,
  Python and Node, `sh benchmarks/bigint/run.sh`.
  - Since #518 it is faster than Python in every case, than a Ruby
    built without GMP in every case, and than Node in about half.
  - GMP is 2× to 8× faster in most cases, and so is a Ruby built with
    GMP in its arithmetic of large values (#519).
  - [Its README](../benchmarks/bigint/README.md) has the table.

## Properties and methods

| On | Property or method | Gives |
|---|---|---|
| a literal | `123n`, `0xffn`, `0b101n` | a `BigInt` (#508) |
| the type | `BigInt(n)` | of an integer, an `i64` or a `u64` |
| | `BigInt(text)`, `BigInt(text, base)` | of a `cstr` or a `String` by reference, read as `i64(s)` reads it |
| | `BigInt(bools)` | of a `[bool]`, its bits, place 0 first, the last its sign (#531) |
| a `BigInt` | `.string` | its literal, `123n`, a String, which print shows (#506, #509) |
| | `.hex`, `.oct`, `.bin` | its literal in base 16, 8 or 2, `+0xffn`, `-0o17n`, `+0b101n` (#509) |
| | `.text(base)` | its bare digits in a base from 2 to 36, a String |
| | `.isZero`, `.isNegative` | bools |
| | `.bits` | its bits, an `Array<bool>`, place 0 first, the last its sign (#531) |
| | `.bits[n]` | bit `n`, a `bool`, past its top the sign; set with `=`, `\|=`, `&=`, `~=` (#531) |
| | `.bits[n].flip()` | flips bit `n`, in place (#531) |
| | `.sign` | -1, 0 or 1, an `i64`, as integers' `.sign` (#511) |
| | `.exactI64`, `.exactU64` | an `i64?`, a `u64?`: `none` where it does not fit (#511) |
| | `b ** e`, `.pow(e)` | `b` to the `e`, an `i64` or a `BigInt`, 0 or more (#511) |
| | `.pow(e, m)` | `b` to the `e`, mod `m`, Python's; a `BigInt` or an `i64` each (#511) |
| | `.gcd(b)`, `.lcm(b)` | the greatest common divisor and the least common multiple, of a `BigInt` or an `i64` (#511) |
| | `.isqrt()` | the floor of the square root (#511) |
| | `x += y`, `x -= y`, `x *= n` | in place, of a `BigInt` or an `i64` `y`, an `i64` `n` (#518) |
| a function | `pow(b, e, m)` | Python's, one of the three at least a `BigInt`; lent (#510, #511) |
| | `.abs` | its magnitude, a `BigInt` |
| | `.i64`, `.u64` | the nearest i64 and u64, past the range its limit (#513); `i64(b)` and `u64(b)` too (#512) |
| | `.i128` | the nearest i128, past the range its limit; `i128(b)` too (#830) |
| | `.f64` | the nearest double, about; `f64(b)` too (#512) |
| | `.copy()` | a new `BigInt` of the same value |
| | `+ - * / %`, `== != < <= > >=`, `& \| ~ << >>`, `-b`, `~b` | with a `BigInt` or an `i64` on the other side; `<<` and `>>` by an `i64` |
| | `+b` | its value, a new `BigInt` of a variable's; `+0xffn` is `255n` (#563) |
| | `.i` | with `#import <BigNum>`, a `CBI`, `CBI(0, b)`: a Gaussian integer of any size, as `3n - 4n.i` ([bignum.md](bignum.md), #820) |

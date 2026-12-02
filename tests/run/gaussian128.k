// ci128 (#830): a Gaussian integer of two i128s, the prelude's with no
// import, complexInt128 by its long name; ci64's kin, with the same
// makers, operators, gcd, ** and text, an i128 on either side, and n.i
// of an i128. Its quotient is reckoned in 256 bits
#import <BigNum>
let main():i32 {
    // making one, and showing it
    let z = ci128(3, -4)
    println(z, " ", z.typename, " ", z.real, " ", z.imag.typename, " ", sizeof(ci128), " ", z.dec, " ", z.hex)
    let big:i128 = i128("100000000000000000000000000000")
    let w = big - big.i * 2
    println(w, " ", (big.i).typename, " ", w.i, " ", -w)
    println(4.i, " ", (4.i).typename)                    // a literal's is a ci64 still
    let named:complexInt128 = complexInt128(3)
    println(named, " ", named.typename, " ", ci128(ci64(2, -3)), " ", ci64(ci128(1, 2)), " ", ci128(cf64(2.9, -3.9)), " ", cf64(ci128(1, 2)), " ", cf32(ci128(1, 2)).typename)
    // + - * / %, and an i128 or an i64 on either side
    let a = ci128(7, 3)
    let b = ci128(2, -1)
    println(a + b, " ", a - b, " ", a * b, " ", a / b, " ", a % b, " ", a / b * b + a % b == a)
    var n:i64 = 2
    var k:i128 = 3
    println(a + 1, " ", 1 + a, " ", a - k, " ", k - a, " ", a * n, " ", n * a, " ", a == ci128(7, 3), " ", a != a)
    println(ci128(7) / ci128(2), " ", ci128(-7) / ci128(2), " ", ci128(7) % ci128(2), " ", ci128(-7) % ci128(2))
    println(ci128(7, -7) / 2, " ", ci128(7, -7) % 2, " ", 7 / ci128(0, 2), " ", 7 % ci128(0, 2))
    // past an i64, the quotient in 256 bits
    let t:i128 = i128("1000000000000000000000000000000000")
    let p = ci128(t * 7 + 1, t * 3)
    let q = ci128(t * 2, 0 - t)
    println(p / q, " ", p % q, " ", p / q * q + p % q == p)
    println(gcd(p * ci128(3, 2), q * ci128(3, 2)) == gcd(p, q) * ci128(3, 2), " ", gcd(p, q))
    // gcd, powers, the conjugate, the norm, an i128, and the magnitude and the angle, floats
    println(gcd(ci128(4, 7), ci128(1, -8)), " ", gcd(ci128(12), ci128(18)), " ", gcd(ci128(0), ci128(0)), " ", ci128(5).gcd(ci128(2, 1)))
    let u = ci128(1, 1)
    println(u ** 2, " ", u ** 100, " ", pow(u, 0), " ", u.pow(3), " ", conj(u), " ", norm(ci128(3, 4)), " ", u.norm().typename, " ", abs(ci128(3, 4)))
    // of text, the least and the greatest too; text that is none is 0
    println(ci128("(3-4.i)"), " ", ci128("-4.i"), " ", ci128("{real: 3, imag: -4}"), " ", ci128("abc"), " ", ci128("ff+10.i", 16))
    let e = ci128(i128.max, i128.min)
    println(e, " ", ci128(e.hex, 16) == e, " ", ci128(e.dec) == e, " ", ci128(e.cstr) == e, " ", e / e, " ", e % e)
    let e64 = ci64(i64.max, i64.min)                     // a ci64's least imaginary part reads back too
    println(ci64(e64.cstr) == e64, " ", ci64(e64.hex, 16) == e64, " ", ci64(e64.dec) == e64)
    // to and from a CBI, and a BigInt's .i128, the nearest
    let c = CBI(2n ** 100, -5n)
    println(ci128(c), " ", CBI(ci128(c)) == c, " ", ci128(CBI(2n ** 200, -(2n ** 200))) == e, " ", (2n ** 100).i128, " ", i128(7n))
    var v = ci128(1, 2)
    v += 1
    v *= v
    v -= ci128(0, 1)
    v /= 2
    v %= ci128(2, 1)
    println(v)
    return 0
}
// out: (3-4.i) ci128 3 i128 32 (+3-4.i) (+0x3-0x4.i)
// out: (100000000000000000000000000000-200000000000000000000000000000.i) ci128 (200000000000000000000000000000+100000000000000000000000000000.i) (-100000000000000000000000000000+200000000000000000000000000000.i)
// out: (0+4.i) ci64
// out: (3+0.i) ci128 (2-3.i) (1+2.i) (2-3.i) (1.0+2.0.i) cf32
// out: (9+2.i) (5+4.i) (17-1.i) (2+2.i) (1+1.i) true
// out: (8+3.i) (8+3.i) (4+3.i) (-4-3.i) (14+6.i) (14+6.i) true false
// out: (3+0.i) (-3+0.i) (1+0.i) (-1+0.i)
// out: (3-3.i) (1-1.i) (0-3.i) (1+0.i)
// out: (2+2.i) (1000000000000000000000000000000001+1000000000000000000000000000000000.i) true
// out: true (1+0.i)
// out: (3+2.i) (6+0.i) (0+0.i) (2+1.i)
// out: (0+2.i) (-1125899906842624+0.i) (1+0.i) (-2+2.i) (1-1.i) 25 i128 5.0
// out: (3-4.i) (0-4.i) (3-4.i) (0+0.i) (255+16.i)
// out: (170141183460469231731687303715884105727-170141183460469231731687303715884105728.i) true true true (1+0.i) (0+0.i)
// out: true true true
// out: (1267650600228229401496703205376-5.i) true true 1267650600228229401496703205376 7
// out: (1+1.i)

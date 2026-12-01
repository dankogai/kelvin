// ci64 (#819): a Gaussian integer, a complex number of two i64s, the
// prelude's with no import, complexInt64 by its long name. + - * are
// exact; a / b is cut toward zero in each part, as an integer's quotient
// is, and a % b is what that leaves; gcd(a, b) is Euclid's, by the
// nearest quotient. n.i of an i64 is ci64(0, n), so 3 - 4.i is one
let main():i32 {
    // making one, and showing it: both parts always, as a cf64's
    let z = ci64(3, -4)
    println(z, " ", z.typename, " ", z.real, " ", z.imag, " ", sizeof(ci64), " ", z.dec, " ", z.hex)
    let w = 3 - 4.i
    println(w == z, " ", 2.i, " ", (2.i).typename, " ", 1 + 2.i, " ", 5.i * 5.i, " ", z.i, " ", -z)
    let named:complexInt64 = complexInt64(3)
    println(named, " ", named.typename, " ", ci64(cf64(2.9, -3.9)), " ", cf64(ci64(1, 2)), " ", cf32(ci64(1, 2)).typename)
    // + - * / %, and an i64 on either side
    let a = ci64(7, 3)
    let b = ci64(2, -1)
    println(a + b, " ", a - b, " ", a * b, " ", a / b, " ", a % b, " ", a / b * b + a % b == a)
    println(a + 1, " ", 1 + a, " ", a - 1, " ", 1 - a, " ", a * 2, " ", 2 * a, " ", a == ci64(7, 3), " ", a != a)
    // a quotient is cut toward zero, as 7 / 2 and -7 / 2 are
    println(ci64(7) / ci64(2), " ", ci64(-7) / ci64(2), " ", ci64(7) % ci64(2), " ", ci64(-7) % ci64(2))
    println(ci64(7, -7) / 2, " ", ci64(7, -7) % 2, " ", 7 / ci64(0, 2), " ", 7 % ci64(0, 2))
    var v = ci64(1, 2)
    v += 1
    v *= v
    v -= ci64(0, 1)
    v /= 2
    v %= ci64(2, 1)
    println(v)
    // gcd, of real > 0 and imag >= 0 among the four that differ by a unit
    println(gcd(ci64(4, 7), ci64(1, -8)), " ", gcd(ci64(12), ci64(18)), " ", gcd(ci64(0), ci64(0)), " ", gcd(ci64(0), ci64(0, -5)))
    println(ci64(5).gcd(ci64(2, 1)), " ", gcd(ci64(-3, -4), ci64(0)), " ", gcd(ci64(3, 4), ci64(4, -3)))
    // powers, the conjugate, the norm, an integer, and the magnitude and the angle, floats
    let u = ci64(1, 1)
    println(u ** 2, " ", u ** 8, " ", pow(u, 0), " ", u.pow(3), " ", conj(u), " ", u.conj())
    println(norm(ci64(3, 4)), " ", ci64(3, 4).norm().typename, " ", abs(ci64(3, 4)), " ", ci64(0, 1).arg() * 2.0 == f64.pi)
    // of text: what print writes, .dec, and .hex with its base; text that is none is 0
    println(ci64("(3-4.i)"), " ", ci64("3"), " ", ci64("-4.i"), " ", ci64(" ( 3 + 4.i ) "), " ", ci64("{real: 3, imag: -4}"))
    println(ci64("abc"), " ", ci64("1.5"), " ", ci64("3+4"), " ", ci64("3-4.i x"), " ", ci64("ff", 99))
    let h = ci64(255, -16)
    println(ci64(h.hex, 16), " ", ci64(h.dec), " ", ci64(h.cstr) == h, " ", ci64("ff+10.i", 16), " ", ci64("-0b11+0b1.i", 2), " ", ci64("z-z.i", 36))
    let s = $"(12+5.i)"
    println(`${h}`, " ", h.string.typename, " ", ci64(&s), " ", ci64(&s).norm())
    // of variables, in an array, and by the prelude's name
    var n = 2
    let zs = [ci64(n, n), n.i, (n + 1).i]
    println(zs, " ", zs[0] * zs[0].conj(), " ", Kelvin.ci64(1, 2), " ", Kelvin.gcd(Kelvin.ci64(6), Kelvin.ci64(4)))
    return 0
}
// out: (3-4.i) ci64 3 -4 16 (+3-4.i) (+0x3-0x4.i)
// out: true (0+2.i) ci64 (1+2.i) (-25+0.i) (4+3.i) (-3+4.i)
// out: (3+0.i) ci64 (2-3.i) (1.0+2.0.i) cf32
// out: (9+2.i) (5+4.i) (17-1.i) (2+2.i) (1+1.i) true
// out: (8+3.i) (8+3.i) (6+3.i) (-6-3.i) (14+6.i) (14+6.i) true false
// out: (3+0.i) (-3+0.i) (1+0.i) (-1+0.i)
// out: (3-3.i) (1-1.i) (0-3.i) (1+0.i)
// out: (1+1.i)
// out: (3+2.i) (6+0.i) (0+0.i) (5+0.i)
// out: (2+1.i) (3+4.i) (3+4.i)
// out: (0+2.i) (16+0.i) (1+0.i) (-2+2.i) (1-1.i) (1-1.i)
// out: 25 i64 5.0 true
// out: (3-4.i) (3+0.i) (0-4.i) (3+4.i) (3-4.i)
// out: (0+0.i) (0+0.i) (0+0.i) (0+0.i) (0+0.i)
// out: (255-16.i) (255-16.i) true (255+16.i) (-3+1.i) (35-35.i)
// out: (255-16.i) String (12+5.i) 169
// out: [(2+2.i), (0+2.i), (0+3.i)] (8+0.i) (1+2.i) (2+0.i)

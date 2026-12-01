// CBI (#820): a Gaussian integer of any size, a complex number of two
// BigInts, <BigNum>'s, complexBigInt by its long name; as math's ci64 is
// of two i64s. + - * are exact; a / b is cut toward zero in each part,
// as a BigInt's quotient is, and a % b is what that leaves; gcd(a, b) is
// Euclid's, by the nearest quotient. n.i of a BigInt is CBI(0, n)
#import <BigNum>
let main():i32 {
    // making one, and showing it: both parts always, each a BigInt's text
    let z = CBI(3, -4)
    println(z, " ", z.typename, " ", z.real, " ", z.imag, " ", z.hex, " ", z.oct, " ", z.bin)
    let w = 3n - 4n.i
    println(w == z, " ", 2n.i, " ", (2n.i).typename, " ", 1 + 2n.i, " ", 5n.i * 5n.i, " ", z.i, " ", -z)
    let named:complexBigInt = complexBigInt(3n)
    println(named, " ", named.typename, " ", CBI(ci64(2, -3)), " ", ci64(CBI(1, 2)), " ", CBR(CBI(1, 2)), " ", cf64(CBI(1, 2)))
    // + - * / %, and a BigInt or an i64 on either side
    let a = CBI(7, 3)
    let b = CBI(2, -1)
    println(a + b, " ", a - b, " ", a * b, " ", a / b, " ", a % b, " ", a / b * b + a % b == a)
    println(a + 1, " ", 1n + a, " ", a - 1n, " ", 1 - a, " ", a * 2, " ", 2n * a, " ", a == CBI(7, 3), " ", a != a)
    // a quotient is cut toward zero, as 7n / 2n and -7n / 2n are
    println(CBI(7) / CBI(2), " ", CBI(-7) / CBI(2), " ", CBI(7) % CBI(2), " ", CBI(-7) % CBI(2))
    println(CBI(7, -7) / 2, " ", CBI(7, -7) % 2n, " ", 7 / CBI(0, 2), " ", 7n % CBI(0, 2))
    var v = CBI(1, 2)
    v += 1
    v *= v
    v -= CBI(0, 1)
    v /= 2
    v %= CBI(2, 1)
    println(v)
    // gcd, of real > 0 and imag >= 0 among the four that differ by a unit
    println(gcd(CBI(4, 7), CBI(1, -8)), " ", gcd(CBI(12), CBI(18)), " ", gcd(CBI(0), CBI(0)), " ", gcd(CBI(0), CBI(0, -5)))
    println(CBI(5).gcd(CBI(2, 1)), " ", gcd(CBI(-3, -4), CBI(0)), " ", gcd(CBI(3, 4), CBI(4, -3)))
    // powers, the conjugate and the norm, a BigInt
    let u = CBI(1, 1)
    println(u ** 2, " ", u ** 8, " ", pow(u, 0), " ", u.pow(3), " ", conj(u), " ", u.conj(), " ", norm(CBI(3, 4)), " ", CBI(3, 4).norm().typename)
    // past an i64: all of it exact
    let big = CBI(2n ** 70, -(3n ** 50))
    println(big, " ", big * big.conj() == CBI(big.norm()), " ", (big * CBI(5, 7)) / big, " ", (big * CBI(5, 7)) % big)
    println(gcd(big * CBI(3, 2), big * CBI(1, 4)) == gcd(big, big), " ", CBI(3, 4) ** 20, " ", ci64(CBI(3, 4) ** 40))
    // of text: what print writes, and .hex, .oct and .bin with their bases; text that is none is 0
    println(CBI("(3n-4n.i)"), " ", CBI("3"), " ", CBI("-4n.i"), " ", CBI(" ( 3 + 4.i ) "), " ", CBI("{real: 3n, imag: -4n}"))
    println(CBI("abc"), " ", CBI("1.5"), " ", CBI("3+4"), " ", CBI("3n-4n.i x"), " ", CBI("ff", 99))
    let h = CBI(255, -16)
    println(CBI(h.hex, 16), " ", CBI(h.oct, 8), " ", CBI(h.bin, 2), " ", CBI(h.cstr) == h, " ", CBI("ff+10.i", 16), " ", CBI("z-z.i", 36))
    let s = $"(12n+5n.i)"
    println(`${h}`, " ", h.string.typename, " ", CBI(&s), " ", CBI(&s).norm(), " ", ci64("3n-4n.i"), " ", ci64(s.cstr))
    // in an array
    let zs = $[CBI(1, 2), 3n.i]
    println(zs, " ", zs[1] * zs[0])
    return 0
}
// out: (3n-4n.i) CBI 3n -4n (+0x3n-0x4n.i) (+0o3n-0o4n.i) (+0b11n-0b100n.i)
// out: true (0n+2n.i) CBI (1n+2n.i) (-25n+0n.i) (4n+3n.i) (-3n+4n.i)
// out: (3n+0n.i) CBI (2n-3n.i) (1+2.i) ((1n/1n)+(2n/1n).i) (1.0+2.0.i)
// out: (9n+2n.i) (5n+4n.i) (17n-1n.i) (2n+2n.i) (1n+1n.i) true
// out: (8n+3n.i) (8n+3n.i) (6n+3n.i) (-6n-3n.i) (14n+6n.i) (14n+6n.i) true false
// out: (3n+0n.i) (-3n+0n.i) (1n+0n.i) (-1n+0n.i)
// out: (3n-3n.i) (1n-1n.i) (0n-3n.i) (1n+0n.i)
// out: (1n+1n.i)
// out: (3n+2n.i) (6n+0n.i) (0n+0n.i) (5n+0n.i)
// out: (2n+1n.i) (3n+4n.i) (3n+4n.i)
// out: (0n+2n.i) (16n+0n.i) (1n+0n.i) (-2n+2n.i) (1n-1n.i) (1n-1n.i) 25n BigInt
// out: (1180591620717411303424n-717897987691852588770249n.i) true (5n+7n.i) (0n+0n.i)
// out: true (91004468168113n-28515500892816n.i) (9223372036854775807-9223372036854775808.i)
// out: (3n-4n.i) (3n+0n.i) (0n-4n.i) (3n+4n.i) (3n-4n.i)
// out: (0n+0n.i) (0n+0n.i) (0n+0n.i) (0n+0n.i) (0n+0n.i)
// out: (255n-16n.i) (255n-16n.i) (255n-16n.i) true (255n+16n.i) (35n-35n.i)
// out: (255n-16n.i) String (12n+5n.i) 169n (3-4.i) (12+5.i)
// out: [(1n+2n.i), (0n+3n.i)] (-6n+3n.i)

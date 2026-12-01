// f128's attributes (#814), as an f64's: the type's constants, the sign
// and the two integers a number is with it, its text with a sign and its
// hex float, the whole numbers about it, and random ones
let main():i32 {
    // the constants, each the nearest f128
    println(f128.pi, " ", f128.tau, " ", f128.e)
    println(f128.ln2, " ", f128.ln10, " ", f128.log2e, " ", f128.log10e, " ", f128.sqrt2)
    println(f128.greatestFiniteMagnitude, " ", f128.leastNormalMagnitude, " ", f128.leastNonzeroMagnitude)
    println(f128.ulpOfOne, " ", f128.radix, " ", f128.signalingNaN, " ", f128.max == f128.greatestFiniteMagnitude, " ", f128.min == f128.leastNormalMagnitude, " ", f128.epsilon == f128.ulpOfOne)
    println(f128.pi.f64 == f64.pi, " ", f128.sqrt2 * f128.sqrt2 - 2, " ", 1 + f128.ulpOfOne > 1, " ", 1 + f128.ulpOfOne / 2 == 1)
    // its sign, its magnitude, and the two integers: x is sign * significand * 2 ** exponent
    let x:f128 = -1.5
    println(x.sign, " ", x.abs, " ", x.exponent, " ", x.significand, " ", f128(x.sign, x.exponent, x.significand) == x)
    let t:f128 = 0.1
    println(t.exponent, " ", t.significand, " ", f128(1, t.exponent, t.significand) == t)
    println(f128.zero.sign, " ", (-f128.zero).sign, " ", f128.nan.sign, " ", f128.zero.exponent, " ", f128.zero.significand, " ", f128.infinity.exponent, " ", f128.infinity.significand, " ", f128.nan.significand)
    // of three integers, any of them: the nearest, a tie to the even one
    println(f128(1, -1, 3), " ", f128(-1, 0, -6), " ", f128(1, 0, 6), " ", f128(-1, 0, 0), " ", f128(2, 0, 1), " ", f128(1, 20000, 1), " ", f128(1, -20000, 1))
    // its text with a sign, and its hex float, which read back
    println(t.dec, " ", (-t).dec, " ", f128(2).dec, " ", f128.infinity.dec, " ", f128.nan.dec)
    println(t.hex, " ", (-t).hex, " ", f128(8).hex, " ", f128(1).hex, " ", f128(0.375).hex)
    println(f128.zero.hex, " ", (-f128.zero).hex, " ", f128.infinity.hex, " ", (-f128.infinity).hex, " ", f128.nan.hex)
    println(f128.leastNonzeroMagnitude.hex, " ", f128.max.hex, " ", f128.pi.hex)
    println(f128(t.hex.cstr) == t, " ", f128(t.dec.cstr) == t, " ", f128(f128.pi.hex.cstr) == f128.pi)
    // the whole numbers about it: down, up, toward zero, and the nearest, a half away from zero
    let h:f128 = 2.5
    println(h.floor(), " ", h.ceil(), " ", h.trunc(), " ", h.round(), " ", (-h).floor(), " ", (-h).ceil(), " ", (-h).trunc(), " ", (-h).round())
    let s:f128 = -0.4
    println(s.round(), " ", s.ceil(), " ", s.floor(), " ", f128(3.5).round(), " ", f128(1e40).floor(), " ", f128.infinity.floor(), " ", f128.nan.round())
    // random ones: from 0.0 up to 1.0, up to a limit, and from a start up to one
    let r = f128.random()
    let u = f128.random(10)
    let v = f128.random(-1, 1)
    println(r >= 0 && r < 1, " ", u >= 0 && u < 10, " ", v >= -1 && v < 1, " ", r != f128.random(), " ", f128.random(2.5, 3) >= 2.5)
    return 0
}
// out: 3.1415926535897932384626433832795028 6.28318530717958647692528676655900559 2.71828182845904523536028747135266231
// out: 0.693147180559945309417232121458176575 2.30258509299404568401799145468436418 1.44269504088896340735992468100189204 0.434294481903251827651128918916605096 1.41421356237309504880168872420969798
// out: 1.18973149535723176508575932662800702e+4932 3.3621031431120935062626778173217526e-4932 6.47517511943802511092443895822764655e-4966
// out: 1.92592994438723585305597794258492732e-34 2 nan true true true
// out: true -1.92592994438723585305597794258492732e-34 true true
// out: -1 1.5 -1 3 true
// out: -115 4153837486827862102824397063376077 true
// out: 1 -1 1 0 0 0 1 0
// out: 1.5 6.0 6.0 -0.0 nan inf 0.0
// out: +0.100000000000000000000000000000000005 -0.100000000000000000000000000000000005 +2.0 +inf nan
// out: +0x1.999999999999999999999999999ap-4 -0x1.999999999999999999999999999ap-4 +0x1p+3 +0x1p0 +0x1.8p-2
// out: +0x0p0 -0x0p0 +inf -inf nan
// out: +0x1p-16494 +0x1.ffffffffffffffffffffffffffffp+16383 +0x1.921fb54442d18469898cc51701b8p+1
// out: true true true
// out: 2.0 3.0 2.0 3.0 -3.0 -2.0 -2.0 -3.0
// out: -0.0 -0.0 -1.0 4.0 1e+40 inf nan
// out: true true true true true

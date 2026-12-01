// f128's ** and the functions BigFloat has not, with #import <BigNum>
// (#823): x ** y is pow's, with an f128, an i64, a u64 or an f64 on
// either side; cbrt, log2, log10, expm1, log1p and hypot, each the
// nearest f128, a function and a method
#import <BigNum>
let main():i32 {
    let x = f128(2)
    var n:i64 = 3
    println(x ** 10, " ", x ** 0.5, " ", x ** 0.5 == sqrt(x), " ", 2 ** f128(0.5) == f128.sqrt2, " ", x ** n, " ", n ** x, " ", x ** -1)
    var p = f128(3)
    p **= 4
    println(p, " ", (x ** 10).typename)
    // to a whole number of 64 or less it is the nearest f128 always: x ** -1 is 1 / x, x ** 2 is x * x
    let near = (f128){0xffffffffffffffff, 0x4001ffffffffffff}   // the f128 below 8
    println(near ** -1 == 1 / near, " ", near ** 2 == near * near, " ", x ** 64, " ", x ** -64, " ", (-x) ** 3, " ", f128(3) ** 40, " ", f128(10) ** -2 == f128(0.01))
    // the cube root, of either sign, whole of a cube
    println(cbrt(f128(27)), " ", cbrt(f128(-8)), " ", cbrt(x), " ", cbrt(f128(12345) * 12345 * 12345), " ", cbrt(f128(-0.0)), " ", cbrt(-f128.infinity))
    // the logarithms of base 2 and 10, whole of their powers
    println(log2(f128(8)), " ", log2(f128(0.125)), " ", log2(f128(10)), " ", log2(f128.min), " ", log2(f128.leastNonzeroMagnitude))
    println(log10(f128(1000)), " ", log10(f128(1e22)), " ", log10(x), " ", log10(x) == f128.ln2 / f128.ln10, " ", log10(f128(0)), " ", log2(f128(-1)))
    // right where x is small, where exp(x) - 1 and log(1 + x) of an f128 lose most of their digits
    let t:f128 = 1e-30
    println(expm1(t), " ", log1p(t), " ", exp(t) - 1, " ", log(1 + t))
    println(expm1(f128(1)), " ", log1p(f128(1)) == f128.ln2, " ", expm1(f128(-800)), " ", log1p(f128(-1)), " ", log1p(f128(-2)), " ", expm1(-f128.infinity))
    let s:f128 = 1e-40
    println(expm1(s) == s, " ", log1p(s) == s, " ", expm1(f128(-0.0)), " ", log1p(f128.infinity))
    // the root of the two squares' sum, with no overflow
    println(hypot(f128(3), f128(4)), " ", hypot(f128.max, f128.max), " ", hypot(f128.max / 2, f128.max / 2) < f128.max, " ", hypot(f128.min, f128.min))
    println(hypot(f128(1e300), f128(1)) == f128(1e300), " ", f128(3).hypot(f128(-4)), " ", hypot(f128.nan, f128.infinity), " ", hypot(f128.nan, x), " ", hypot(f128(0), f128(-5)))
    // as methods
    println(x.cbrt() == cbrt(x), " ", x.log2(), " ", x.log10() == log10(x), " ", x.expm1() == expm1(x), " ", x.log1p() == log1p(x))
    return 0
}
// out: 1024.0 1.41421356237309504880168872420969798 true true 8.0 9.0 0.5
// out: 81.0 f128
// out: true true 18446744073709551616.0 5.42101086242752217003726400434970856e-20 -8.0 12157665459056928801.0 true
// out: 3.0 -2.0 1.25992104989487316476721060727822834 12345.0 -0.0 -inf
// out: 3.0 -3.0 3.32192809488736234787031942948939029 -16382.0 -16494.0
// out: 3.0 22.0 0.30102999566398119521373889472449302 true -inf nan
// out: 1.0000000000000000000000000000005e-30 9.99999999999999999999999999999499998e-31 9.99942827125852854906663747790094264e-31 9.99942827125852854906663747789594265e-31
// out: 1.71828182845904523536028747135266251 true -1.0 -inf nan -1.0
// out: true true -0.0 inf
// out: 5.0 inf true 4.75473186308633355902452847925549301e-4932
// out: true 5.0 inf nan 5.0
// out: true 1.0 true true true

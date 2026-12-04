// An f128's sines and their inverses with no import (#836): sin, cos, tan, asin, acos, atan and
// atan2 are the prelude's own, reckoned in the working number of 256 bits of modules/f128.k
// (#835) and rounded once, where they were BigFloat's, with #import <BigNum>. An angle of any
// size is brought within a quarter turn by 2 / pi's bits, 16896 of them, so that the sine of
// the f128 nearest pi, and of 2^16383, is the nearest f128. atan2 of a zero keeps its sign, as
// C's (#885).
let main():i32 {
    let x = f128("0.5")
    println(sin(x), " ", cos(x), " ", tan(x))
    println(asin(x), " ", acos(x), " ", atan(x))
    println(x.sin() == sin(x), " ", x.cos() == cos(x), " ", x.tan() == tan(x), " ", x.asin() == asin(x), " ", x.acos() == acos(x), " ", x.atan() == atan(x))
    println(atan2(f128(1), f128(-1)), " ", f128(-1).atan2(f128(-1)), " ", atan(f128(1)) * 4 == f128.pi, " ", acos(f128(-1)) == f128.pi, " ", asin(f128(1)) * 2 == f128.pi)
    println(sin(x) * sin(x) + cos(x) * cos(x), " ", tan(x) == sin(x) / cos(x), " ", sin(asin(x)) == x, " ", atan(tan(x)) == x)
    // pi is not the f128 nearest it: its sine is what is left, and so of any number of turns
    println(sin(f128.pi), " ", cos(f128.pi), " ", tan(f128.pi / 2))
    println(sin(f128(100)), " ", cos(f128("1e30")), " ", tan(f128("1e300")), " ", sin(f128("1e4900")), " ", cos(f128.greatestFiniteMagnitude))
    println(sin(f128(-100)) == -sin(f128(100)), " ", cos(f128(-100)) == cos(f128(100)), " ", tan(f128(-100)) == -tan(f128(100)))
    // what is small keeps its bits
    let t = f128("1e-40")
    println(sin(t), " ", tan(t), " ", asin(t), " ", atan(t), " ", cos(t) == f128(1), " ", acos(t) * 2 == f128.pi)
    println(sin(f128.leastNonzeroMagnitude) == f128.leastNonzeroMagnitude, " ", atan2(f128.leastNonzeroMagnitude, f128(3)), " ", atan2(t, f128("1e4000")))
    // near 1 and far
    let u = f128(1) - f128(1, -113, 1)                   // the f128 below 1
    println(asin(u), " ", acos(u), " ", acos(-u), " ", atan(f128("1e40")), " ", atan(f128("-1e4000")))
    // the ends
    let z = f128.zero
    let inf = f128.infinity
    println(sin(-z), " ", tan(-z), " ", asin(-z), " ", atan(-z), " ", cos(-z), " ", acos(z), " ", acos(f128(1)))
    println(sin(inf), " ", cos(-inf), " ", tan(inf), " ", sin(f128.nan), " ", asin(f128(2)), " ", acos(f128(-2)))
    println(asin(f128(-1)), " ", atan(inf), " ", atan(-inf))
    println(atan2(z, f128(1)), " ", atan2(-z, f128(1)), " ", atan2(z, f128(-1)), " ", atan2(-z, f128(-1)), " ", atan2(z, z), " ", atan2(-z, -z), " ", atan2(f128.nan, x))
    println(atan2(f128(1), z), " ", atan2(f128(-1), -z), " ", atan2(inf, x), " ", atan2(-inf, -inf), " ", atan2(inf, inf), " ", atan2(inf, -inf))
    println(atan2(f128(1), inf), " ", atan2(f128(-1), inf), " ", atan2(f128(1), -inf), " ", atan2(f128(-1), -inf), " ", atan2(f128(-1), f128("-1e4000")))
    return 0
}
// out: 0.479425538604203000273287935215571402 0.877582561890372716116281582603829681 0.546302489843790513255179465780285354
// out: 0.523598775598298873077107230546583832 1.04719755119659774615421446109316766 0.463647609000806116214256231461214397
// out: true true true true true true
// out: 2.3561944901923449288469825374596271 -2.3561944901923449288469825374596271 true true true
// out: 1.0 true true true
// out: 8.67181013012378102479704402604335225e-35 -1.0 2.306323558737156172766198381637374e+34
// out: -0.506365641109758793656557610459785419 -0.99593119440539570239424858799704868 3.87918511414787145650571997998118769 -0.172428467859133891526048075202318767 -0.306362710825090314886600224484400201
// out: true true true
// out: 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 true true
// out: true 0.0 9.99999999999999999999999999999999983e-4041
// out: 1.57079632679489660535353388382529464 1.38777878078144567552953958511352539e-17 3.14159265358979322458485557546504604 1.5707963267948966192313216916397514 -1.5707963267948966192313216916397514
// out: -0.0 -0.0 -0.0 -0.0 1.0 1.5707963267948966192313216916397514 0.0
// out: nan nan nan nan nan nan
// out: -1.5707963267948966192313216916397514 1.5707963267948966192313216916397514 -1.5707963267948966192313216916397514
// out: 0.0 -0.0 3.1415926535897932384626433832795028 -3.1415926535897932384626433832795028 0.0 -3.1415926535897932384626433832795028 nan
// out: 1.5707963267948966192313216916397514 -1.5707963267948966192313216916397514 1.5707963267948966192313216916397514 -2.3561944901923449288469825374596271 0.785398163397448309615660845819875699 2.3561944901923449288469825374596271
// out: 0.0 -0.0 3.1415926535897932384626433832795028 -3.1415926535897932384626433832795028 -3.1415926535897932384626433832795028

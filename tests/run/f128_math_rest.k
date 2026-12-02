// An f128 has every function an f64 has (#839): exp2, fma, fmod, fmin, fmax and copysign, as
// functions and methods; floor, ceil, round, trunc, fabs and abs as functions too; x.isnan,
// x.isinf, x.isfinite and x.bool; and n.f128 of any number. With no import, each the nearest.
let main():i32 {
    let x = f128("1.5")
    let y = f128("-2.5")
    println(exp2(x), " ", x.exp2(), " ", exp2(f128(10)), " ", exp2(f128("-0.5")))
    println(exp2(f128(-16494)), " ", exp2(f128(-16495)), " ", exp2(f128(16384)), " ", exp2(f128.nan), " ", exp2(-f128.infinity), " ", exp2(-f128.zero))
    // fma is rounded once: (1 + 2^-112)(1 - 2^-112) - 1 is -2^-224, where the product first is 1 and the sum 0
    let a = f128(1) + f128(1, -112, 1)
    let b = f128(1) - f128(1, -112, 1)
    println(fma(a, b, f128(-1)), " ", a * b - 1, " ", a.fma(b, f128(-1)) == fma(a, b, f128(-1)))
    println(fma(x, y, f128(1)), " ", fma(f128.infinity, f128.zero, x), " ", fma(x, f128.infinity, -f128.infinity), " ", fma(-f128.zero, x, f128.zero), " ", fma(f128.zero, x, -f128.zero))
    println(fmod(f128(7), f128(2)), " ", fmod(f128(-7), f128(3)), " ", f128(7).fmod(f128(2)) == f128(7) % 2)
    println(fmin(x, y), " ", fmax(x, y), " ", fmin(f128.nan, x), " ", fmax(x, f128.nan), " ", fmin(f128.zero, -f128.zero), " ", fmax(-f128.zero, f128.zero), " ", x.fmin(y), " ", x.fmax(y))
    println(copysign(x, y), " ", copysign(y, f128.zero), " ", copysign(x, -f128.zero), " ", x.copysign(y))
    println(floor(y), " ", ceil(y), " ", round(y), " ", trunc(y), " ", fabs(y), " ", abs(y), " ", round(f128("0.5")), " ", trunc(f128("-0.5")))
    println(x.isnan, " ", f128.nan.isnan, " ", f128.infinity.isinf, " ", x.isinf, " ", x.isfinite, " ", f128.nan.isfinite, " ", (-f128.infinity).isfinite)
    println(x.bool, " ", f128.zero.bool, " ", (-f128.zero).bool, " ", f128.nan.bool)
    let n:i32 = 3
    let k:i64 = -9007199254740993
    let u:u128 = u128.max
    let d:f64 = 0.1
    println(n.f128, " ", k.f128, " ", u.f128, " ", d.f128, " ", (7:u8).f128, " ", (1.5:f32).f128, " ", x.f128)
    return 0
}
// out: 2.82842712474619009760337744841939597 2.82842712474619009760337744841939597 1024.0 0.707106781186547524400844362104848992
// out: 6.47517511943802511092443895822764655e-4966 0.0 inf nan 0.0 1.0
// out: -3.70920615068742138573173526154763951e-68 0.0 true
// out: -2.75 nan nan 0.0 0.0
// out: 1.0 -1.0 true
// out: -2.5 1.5 1.5 1.5 -0.0 0.0 -2.5 1.5
// out: -1.5 2.5 -1.5 -1.5
// out: -3.0 -2.0 -3.0 -2.0 2.5 2.5 1.0 -0.0
// out: false true true false true false false
// out: true false false true
// out: 3.0 -9007199254740993.0 3.40282366920938463463374607431768211e+38 0.100000000000000005551115123125782702 7.0 1.5 1.5

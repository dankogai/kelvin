// An f128 or a cf128 beside a number of any type in an operator (#843), the user's order: the
// number is made an f128 first, f128(n), as C makes an int a double beside one, where an i32 beside
// an f128 fitted two of its operators equally. And an f128 of C's long double and a long double of an
// f128, f128(q) and clongdouble(x), which do not mix otherwise; the values here are an f64's, the same
// on every platform.
#import <stdlib.h> as C
let main():i32 {
    var x = f128("1.5")
    let a:i8 = -3
    let b:i16 = 300
    let c:i32 = 70000
    let d:i128 = i128.max
    let e:u8 = 200
    let f:u16 = 60000
    let g:u32 = 4000000000
    let h:u128 = u128.max
    let k:f32 = 0.75
    println(x + a, " ", b * x, " ", x - c, " ", x / d, " ", e + x)
    println(x < f, " ", g >= x, " ", x * h, " ", x + k)
    println(x ** c, " ", c ** x == f128(70000) ** x, " ", x % e, " ", a == x, " ", x != b)
    x += c
    x -= a
    x *= e
    x /= f
    println(x)
    let z = cf128(f128(1), f128(2))
    println(z * c, " ", e + z, " ", z / a, " ", z == z)
    let q:clongdouble = strtold("2.5", nowhere)
    let dd:f64 = 0.1
    let r:clongdouble = dd
    println(f128(q), " ", f128(r), " ", f128(r) == f128(dd))
    let y = f128("0.1")
    println(f64(clongdouble(y)), " ", f64(y.clongdouble), " ", f128(clongdouble(f128(3))) == f128(3))
    println(f128(-q), " ", f128(r - r), " ", f128(-(r - r)), " ", f128(q / (r - r)), " ", f128((r - r) / (r - r)))
    return 0
}
// out: -1.5 450.0 -69998.5 8.81620763116715630976552402916684258e-39 201.5
// out: true true 5.10423550381407695195061911147652317e+38 2.25
// out: inf true 1.5 false true
// out: 233.34833333333333333333333333333333
// out: (70000.0+140000.0.i) (201.0+2.0.i) (-0.333333333333333333333333333333333317-0.666666666666666666666666666666666635.i) true
// out: 2.5 0.100000000000000005551115123125782702 true
// out: 0.10000000000000001 0.10000000000000001 true
// out: -2.5 0.0 -0.0 inf nan

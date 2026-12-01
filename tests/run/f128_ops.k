// f128's arithmetic (#812): + - * / and the square root, each the nearest
// f128 to what it is exactly, a tie to the even one; with an i64, a u64
// or an f64 on either side, which is made an f128 first, exactly
let main():i32 {
    let x = f128("0.1")
    let y = f128("0.2")
    println(x + y, " ", x - y, " ", x * y, " ", x / y)
    let one = f128(1)
    println(one / 3, " ", 1 / f128(3), " ", one + 1, " ", 3 - one, " ", one * 5, " ", 5 * one)
    // an f64 and an f32 are made an f128 exactly; so is a u64 past an f64's 53 bits
    var d:f64 = 1.5
    var f:f32 = 0.5
    var u:u64 = 18446744073709551615
    var n:i64 = -3
    let two = f128(2)
    println(two + d, " ", d - two, " ", two * f, " ", two + 1.5, " ", 0.5 / two)
    println(two * u, " ", u - two, " ", two + n, " ", n / two)
    println(two < 3, " ", 3 < two, " ", two == 2, " ", 2 == two, " ", two >= 2.0, " ", two > d, " ", two < u, " ", n < two)
    // another integer's type is converted first
    var i:i32 = 3
    println(two + f128(i), " ", two + i as i64)
    // in place
    var a = f128(1)
    a += 1
    a *= 2.5
    a -= f128("0.5")
    a /= 3
    println(a)
    // the square root
    println(two.sqrt(), " ", sqrt(two), " ", sqrt(2.0), " ", f128(4).sqrt(), " ", f128(-1).sqrt(), " ", (-f128.zero).sqrt())
    println(two.sqrt() * two.sqrt() == two, " ", two.sqrt() * two.sqrt() - two)
    // infinities, NaNs and the zeros
    println(two / 0, " ", -two / 0, " ", f128.zero / 0, " ", f128.infinity - f128.infinity, " ", f128.infinity * 0, " ", two * f128.infinity)
    println(two - two, " ", -two + two, " ", -f128.zero + -f128.zero, " ", -f128.zero + f128.zero, " ", f128.zero * -two)
    // past the greatest and below the least
    let big = f128("1e4932")
    println(big * 10, " ", big / big, " ", f128("1e-4960") / 1000000, " ", f128("1e-4960") * f128("1e-10"), " ", f128("6.5e-4966") / 2)
    // a tenth is not exact, as an f64's is not
    println(x + x + x == f128("0.3"), " ", x * 3 == x + x + x, " ", (x * 3).f64 == 0.3)
    var s = f128(0)
    for k in 1...100 { s += 1 / f128(k) }
    println(s)
    var xs = Array<f128>([f128(1), two, f128(3)])
    var t = f128(0)
    for v in xs { t += v * v }
    println(t, " ", xs.map({ $0 * 2 }), " ", t / xs.count)
    return 0
}
// out: 0.300000000000000000000000000000000039 -0.100000000000000000000000000000000005 0.0200000000000000000000000000000000034 0.5
// out: 0.333333333333333333333333333333333317 0.333333333333333333333333333333333317 2.0 2.0 5.0 5.0
// out: 3.5 -0.5 1.0 3.5 0.25
// out: 36893488147419103230.0 18446744073709551613.0 -1.0 -1.5
// out: true false true true true true true true
// out: 5.0 5.0
// out: 1.5
// out: 1.41421356237309504880168872420969798 1.41421356237309504880168872420969798 1.4142135623730951 2.0 nan -0.0
// out: false -1.92592994438723585305597794258492732e-34
// out: inf -inf nan nan nan inf
// out: 0.0 0.0 -0.0 0.0 -0.0
// out: inf 1.0 0.0 0.0 0.0
// out: false true true
// out: 5.18737751763962026080511767565825282
// out: 14.0 [2.0, 4.0, 6.0] 4.66666666666666666666666666666666692

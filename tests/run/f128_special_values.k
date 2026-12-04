// an f128's pow and atan2 at a 0, an infinity and a NaN are C's (C99
// Annex F), as an f64's (#885), where they were BigFloat's old rules:
// anything to the 0 is 1 and 1 to anything, a NaN too; -1 to an
// infinity is 1; a 0 and an infinity keep their sign to an odd power;
// atan2 of a zero keeps its sign, and x of -0.0 is left of 0
let main():i32 {
    let inf = f128.infinity
    let nan = f128.nan
    let z = f128(-0.0)
    println(pow(-inf, f128(3)), " ", pow(-inf, f128(-3)), " ", pow(-inf, f128(2)), " ", pow(-inf, f128(0.5)))
    println(pow(f128(1), nan), " ", pow(nan, f128(0)), " ", pow(nan, z), " ", pow(f128(-1), nan))
    println(pow(f128(-1), inf), " ", pow(f128(-1), -inf), " ", pow(f128(-0.5), inf), " ", pow(f128(-2), inf))
    println(pow(z, f128(3)), " ", pow(z, f128(-3)), " ", pow(z, f128(2)), " ", pow(z, f128(-0.5)))
    println(z ** 3, " ", f128(-2) ** -inf, " ", pow(f128(-1.5), f128(0.5)))
    println(atan2(z, f128(-1)), " ", atan2(f128(0.0), z), " ", atan2(z, f128(0.0)), " ", atan2(z, z))
    println(atan2(z, -inf), " ", atan2(f128(-1), -inf), " ", atan2(f128(-1), inf), " ", atan2(-inf, z))
    return 0
}
// out: -inf -0.0 inf inf
// out: 1.0 1.0 1.0 nan
// out: 1.0 1.0 0.0 inf
// out: -0.0 -inf 0.0 inf
// out: -0.0 0.0 nan
// out: -3.1415926535897932384626433832795028 3.1415926535897932384626433832795028 -0.0 -3.1415926535897932384626433832795028
// out: -3.1415926535897932384626433832795028 -3.1415926535897932384626433832795028 -0.0 -1.5707963267948966192313216916397514

// an f128's pow at a 0 and an infinity keeps the sign to an odd power
// past 64, 2^112 + 1, which is whole and odd, and not to an even one,
// 1e40; atan2 of a -0.0 beside a -0.0 is -pi, as C's (#885, #892)
let main():i32 {
    let y = f128("5192296858534827628530496329220097")
    println(pow(-f128.infinity, y), " ", pow(f128(-0.0), y), " ", pow(f128(-0.0), -y), " ", pow(-f128.infinity, -y))
    let e = f128("1e40")
    println(pow(-f128.infinity, e), " ", pow(f128(-0.0), e), " ", pow(f128(-0.0), -e), " ", pow(-f128.infinity, -e))
    let z = f128(-0.0)
    println(z.pow(f128(5)), " ", atan2(z, z), " ", atan2(f128(0.0), z), " ", pow(f128(-3), -f128.infinity))
    return 0
}
// out: -inf -0.0 -inf -0.0
// out: inf 0.0 inf 0.0
// out: -0.0 -3.1415926535897932384626433832795028 3.1415926535897932384626433832795028 0.0

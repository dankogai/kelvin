// a BigFloat's atan2 of a y below 0 beside an x of -inf is -pi, as C's
// atan2 gives and as beside any finite x (#885), where it was pi; a
// BigFloat has no -0.0, so a 0 beside -inf is pi and beside inf 0
#import <BigNum>
let main():i32 {
    let ninf = BigFloat(-f64.infinity)
    let inf = BigFloat(f64.infinity)
    println(atan2(BigFloat(-1), ninf).f64, " ", atan2(BigFloat(1), ninf).f64)
    println(atan2(BigFloat(-1), inf).f64, " ", atan2(BigFloat(0), ninf).f64)
    println(atan2(BigFloat(-1e300), ninf, 60).f64, " ", atan2(BigFloat(-0.5), BigFloat(-1)).f64)
    println(atan2(ninf, ninf).f64, " ", atan2(ninf, inf).f64)
    return 0
}
// out: -3.1415926535897931 3.1415926535897931
// out: 0.0 3.1415926535897931
// out: -3.1415926535897931 -2.677945044588987
// out: -2.3561944901923448 -0.78539816339744828

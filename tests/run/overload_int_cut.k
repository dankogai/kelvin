// an f64 cut on purpose where an operator's overload takes an i64,
// i64(d), and a float literal with no fraction, 2.0, which is one: built
// by both (#878)
#import <Rational>
let main():int32 {
    let d = 1.5
    var r = 1.over(3) + i64(d)
    r += 2.0
    let z = ci64(1, 2) * i64(d * 2)
    println(r, " ", z)
    return 0
}
// out: (10/3) (3+6.i)

// a choice of float literals, an f64, where an operator of rat64 takes
// an i64: kc's sentence in kelvinc too, where C cut 1.5 (#878, #893)
#import <Rational>
let main():int32 {
    let c = true
    let r = rat64(1, 3) + (c ? 1.5 : 2.5)
    println(r)
    return 0
}
// error: '+' of rat64 takes an i64 here, and this is an f64: write i64(x) to cut it

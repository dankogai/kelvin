// a literal with a fraction beside an operator whose overload takes an
// i64, 1.over(3) + 1.5 of a rat64: kc's sentence in kelvinc too, where
// kelvinc's C cut it to 1 (#878)
#import <Rational>
let main():int32 {
    let r = 1.over(3) + 1.5
    println(r)
    return 0
}
// error: 1.5 has a fraction, and i64 has none: write an integer

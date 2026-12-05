// an f64 beside an operator whose overload takes an i32, r + d of a
// rat32: refused in both, the parameter's type named in the sentence
// and in the cut it suggests, where C cut it (#892)
#import <Rational>
let main():int32 {
    let d = 1.5
    let r = rat32(1, 3) + d
    println(r)
    return 0
}
// error: '+' of rat32 takes an i32 here, and this is an f64: write i32(d) to cut it

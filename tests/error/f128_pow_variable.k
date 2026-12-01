// a variable beside an f128 is no literal: pow(x, d) of an f64 fits none of pow's functions, and
// pow(x, f128(d)) is its value's (#824)
#import <BigNum>
let main():i32 {
    let x = f128(2)
    var d = 0.5
    println(pow(x, d))
    return 0
}
// error: pow(...) fits none of its

// a variable beside a cf128 is no literal: pow(z, d) of an f64 fits none of pow's functions, and
// pow(z, f128(d)) is its value's (#833)
#import <BigNum>
let main():i32 {
    let z = cf128(1, 2)
    var d = 0.5
    println(pow(z, d))
    return 0
}
// error: pow(...) fits none of its

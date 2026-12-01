// x ** y of an f128 is pow's, which comes with #import <BigNum>: with no import it is none (#823)
let main():i32 {
    let x = f128(2)
    println(x ** 10)
    return 0
}
// error: no operator ** takes f128 and f128

// error: 'q' is a clongdouble, and this is an f128: the two do not mix, C's long double being of the platform's size; convert it, as in 'clongdouble(x)'
// an f128 goes where any number is written but a clongdouble (#844), the user's answer: convert it
let main():i32 {
    let x = f128("1.5")
    var q:clongdouble = x
    println(f64(q))
    return 0
}

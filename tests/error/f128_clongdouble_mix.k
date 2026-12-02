// error: '+' of an f128 and a clongdouble: the two do not mix, C's long double being of the platform's size; convert it, as in 'f128(q)'
// an f128 and C's long double do not mix (#843), the user's answer: convert the long double, f128(q)
let main():i32 {
    let x = f128("1.5")
    let q:clongdouble = 2
    println(x + q)
    return 0
}

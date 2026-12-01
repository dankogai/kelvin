// error: '+' fits more than one of its overloads equally: convert an argument, as in 'x as f64'
let main():i32 {
    let x = f128(2)
    var n:i32 = 3
    println(x + n)
    return 0
}

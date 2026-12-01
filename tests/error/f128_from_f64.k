// error: 'x' is an f128, and this is f64
let main():i32 {
    var d:f64 = 0.1
    var x:f128 = d
    println(x)
    return 0
}

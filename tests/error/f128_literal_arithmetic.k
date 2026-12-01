// error: 'x' is an f128, and this is a number
let main():i32 {
    var x:f128 = 0.1 + 0.2
    println(x)
    return 0
}

// x %= 2 of an f64 is x = x % 2: the operator's sentence at '%=', where
// C's error came (#882)
let main():int32 {
    var x = 2.5
    x %= 2
    println(x)
    return 0
}
// error: '%' is of integers, and this is an f64: fmod(x, y) is a float's remainder

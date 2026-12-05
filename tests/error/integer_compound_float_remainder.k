// n %= 2.5 of an integer, the float on the right: the operator's
// sentence of the f64 at '%=' in both, where C's error came (#892)
let main():int32 {
    var n = 5
    n %= 2.5
    println(n)
    return 0
}
// error: '%' is of integers, and this is an f64: fmod(x, y) is a float's remainder

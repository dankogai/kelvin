// x % 2 of a float: Kelvin's words at the operator, where C's error
// came of both compilers' C; fmod is a float's remainder (#882)
let main():int32 {
    let x = 2.5
    println(x % 2)
    return 0
}
// error: '%' is of integers, and this is an f64: fmod(x, y) is a float's remainder

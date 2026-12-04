// '--' of what ',' gives, (a, b)--: b's, in Kelvin's words of both,
// where C said the expression is not assignable at another column of
// each (#884)
let main():int32 {
    var a = 1
    var b = 1.5
    (a, b)--
    return 0
}
// error: '--' is for pointers, and this is f64: write 'x -= 1'

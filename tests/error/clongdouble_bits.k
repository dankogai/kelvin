// error: '.bits' is an integer's bits, each a bool, and this is clongdouble
let main():i32 {
    var a:clongdouble = 1.5
    println(a.bits)
    return 0
}

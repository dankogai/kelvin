// error: a condition must be a bool, not clongdouble: compare it, as in 'x != 0.0'
let main():i32 {
    var a:clongdouble = 1.5
    if a { println(1) }
    return 0
}

// error: an array's count is an integer, and this is clongdouble
let main():i32 {
    var a:clongdouble = 2
    var xs:[i64](a) = [1, 2]
    return 0
}

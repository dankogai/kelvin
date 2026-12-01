// error: a key of a Dictionary is an integer or a String, not clongdouble
let main():i32 {
    var d = Dictionary<clongdouble, i64>()
    println(d)
    return 0
}

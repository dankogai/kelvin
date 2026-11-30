// a borrow where a String goes is no String (#799), a number's and a
// struct's alike: kc left it to C
let main():int32 {
    var x:int64 = 1
    var s:String = &x
    return 0
}
// error: 's' is a String, and this is i64^

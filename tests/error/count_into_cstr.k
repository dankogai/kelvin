// a.count where a cstr goes: an i64 in kelvinc as in kc, where kelvinc
// said a number, and at the member's name in kc as in kelvinc (#888)
let main():int32 {
    var a:[i64](3)
    a[0] = 1
    let s:cstr := a.count
    println(s)
    return 0
}
// error: 's' is a cstr, and this is i64

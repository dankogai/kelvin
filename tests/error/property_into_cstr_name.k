// a number's property read where a cstr goes: at the member's name in kc
// as in kelvinc, where kc said it at the '.' (#889)
let main():int32 {
    var x = 1.5
    let t:cstr := x.abs
    println(t)
    return 0
}
// error: 't' is a cstr, and this is f64

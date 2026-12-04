// p.align where a cstr is returned: an i64, as kc names it, where kelvinc
// said a number (#887)
struct P { x:f64 }
let name(p:P):cstr {
    return p.align
}
let main():int32 {
    var p:P = {1.0}
    println(name(p))
    return 0
}
// error: 'name' returns a cstr, and this is i64

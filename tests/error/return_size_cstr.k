// p.size returned where a cstr goes: a u64, C's size_t, in kelvinc as
// in kc, where kelvinc said a number (#884)
struct P { x:float64 }
let f(p:P):cstr { return p.size }
let main():int32 {
    let p:P = {1.0}
    println(f(p))
    return 0
}
// error: 'f' returns a cstr, and this is u64

// h(c ? q : p) of a clongdouble q and a struct p where an f128 goes: a
// choice of no common type, kc's sentence in kelvinc (#897), where C's
// error of kelvinc's C came, as of c ? q : 1.0 (#884)
struct P { x:f64 }
let h(x:f128):f64 { return 1.0 }
let main():int32 {
    let c = true
    let q:clongdouble = 2.0
    let p:P = {1.0}
    println(h(c ? q : p))
    return 0
}
// error: h takes f128 here, and this is clongdouble: C's function of the name is not called where a Kelvin function has it (#223); declare C's beside it, as in 'let h(x:f64):f64'

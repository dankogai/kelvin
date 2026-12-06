// h(c ? q : p) of a clongdouble q and a struct p where an f128 goes: a
// choice of no common type, kc's sentence in kelvinc (#897), where C's
// error of kelvinc's C came, as of c ? q : 1.0 (#884); the choice's own
// sentence at the '?' in both since, the user's answer (#900)
struct P { x:f64 }
let h(x:f128):f64 { return 1.0 }
let main():int32 {
    let c = true
    let q:clongdouble = 2.0
    let p:P = {1.0}
    println(h(c ? q : p))
    return 0
}
// error: a choice's two values are of one type, and these are clongdouble and P

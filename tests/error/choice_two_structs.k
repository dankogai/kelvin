// var x:P = c ? p : r, a choice of two structs, and so of an f128 or a
// clongdouble beside one: of no common type, in Kelvin's spelling, the
// user's answer (#900)
struct P { x:f64 }
struct Q { y:f64 }
let main():int32 {
    let c = true
    let p:P = {1.0}
    let r:Q = {2.0}
    var x:P = c ? p : r
    println(x.x)
    return 0
}
// error: a choice's two values are of one type, and these are P and Q

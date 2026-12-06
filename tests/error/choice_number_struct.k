// k(c ? q : p), a choice of an f64 and a struct: of no common type, the
// user's answer, at the '?' in both, where C's error of each compiler's C
// came (#900)
struct P { x:f64 }
let k(x:f64):f64 { return x }
let main():int32 {
    let c = true
    let q = 1.5
    let p:P = {1.0}
    println(k(c ? q : p))
    return 0
}
// error: a choice's two values are of one type, and these are f64 and P

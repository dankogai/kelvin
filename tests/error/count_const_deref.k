// q^.count of let q := &p of a let p: const P, read through const, in kc
// as in kelvinc, where kc said P (#893)
struct P { x:float64 }
let main():int32 {
    let p:P = {1.0}
    let q := &p
    println(q^.count)
    return 0
}
// error: '.count' is a property of arrays, and this is const P

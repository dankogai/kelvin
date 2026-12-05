// rr.norm() of a P^^: no member, in kc as in kelvinc, where kc said this
// method is not known (#895)
struct P { x:f64 }
let P.norm():f64 { return .x }
let main():int32 {
    var p:P
    var q := &p
    let rr := &q
    println(rr.norm())
    return 0
}
// error: P^^ has no member 'norm'

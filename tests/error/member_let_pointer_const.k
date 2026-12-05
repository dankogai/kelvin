// rr^.nosuch of let rr := &r, r a let's pointer: P^ const, Kelvin's
// spelling, in kc as in kelvinc, where kc said P^ (#898)
struct P { x:float64 }
let main():int32 {
    var p:P = {1.0}
    let r := &p
    let rr := &r
    println(rr^.nosuch)
    return 0
}
// error: '.nosuch' of P^ const, a pointer: its member is 'rr^^.nosuch'

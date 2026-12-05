// rr^.norm() of a P^^: its member is the receiver as written with one
// more '^', rr^^.norm, where both said p^.norm, a name the program has
// not (#896)
struct P { x:float64; y:float64 }
let P.norm():float64 { return .x * .x + .y * .y }
let main():int32 {
    var p:P = {.x = 1.0, .y = 2.0}
    var r:P^ := &p
    var rr:P^^ := &r
    println(rr^.norm())
    return 0
}
// error: '.norm' of P^, a pointer: its member is 'rr^^.norm'

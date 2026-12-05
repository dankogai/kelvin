// var self in a method's top block: its parameter's name, declared already,
// in both, where C said a redefinition (#895)
struct P { x:f64 }
let P.m():f64 {
    var self = 1
    return 1.0
}
let main():int32 {
    var p:P
    println(p.m())
    return 0
}
// error: 'self' is declared already in this block

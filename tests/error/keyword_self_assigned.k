// a keyword after a method's own '.' where a value is set, .int = 2.0,
// names no member in both, where kelvinc said expected an expression,
// found '.', and kc point has no member 'int': its field is x (#869,
// kept by the review #871)
struct point { x:float64 }
var point.set() { .int = 2.0 }
let main():int32 {
    var p:point = {1.0}
    p.set()
    println(p.x)
    return 0
}
// error: expected a member or method name, found 'int'

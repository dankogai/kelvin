// a keyword after a method's own '.', .int, names no member: the
// sentence of x.int at the word in both, where kelvinc said expected an
// expression, found '.', and kc point has no member 'int': its field
// is x (#869)
struct point { x:float64 }
let point.bad():float64 { return .int }
let main():int32 {
    let p:point = {1.0}
    println(p.bad())
    return 0
}
// error: expected a member or method name, found 'int'

// a keyword after a designator's '.', {.int = 1.0}, names no member:
// the sentence of x.int at the word in both, where kelvinc said
// expected an expression, found '.', and kc 'int' is no member of
// point (#869)
struct point { x:float64 }
let main():int32 {
    let p:point = {.int = 1.0}
    println(p.x)
    return 0
}
// error: expected a member or method name, found 'int'

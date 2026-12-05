// q.count of a pointer to a struct: its member's sentence, 'q^.count',
// as q.nosuch is, in kelvinc as in kc, where kelvinc said the arrays'
// sentence (#898)
struct P { x:float64 }
let main():int32 {
    var p:P = {1.0}
    let q := &p
    println(q.count)
    return 0
}
// error: '.count' of P^, a pointer: its member is 'q^.count'

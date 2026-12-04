// a struct's name before braces, P{1.0}, given to a let of no type:
// kelvinc's needs a type in kc too, where kc said the statement ends
// before the '{' (#880)
struct P { x:f64 }
let main():int32 {
    let p = P{1.0}
    println(p.x)
    return 0
}
// error: 'p' needs a type: write 'p:T = ...' (or 'p:T := ...' for a reference); Kelvin infers a type from literals, bools, values written 'v:T', 'v as T' or 'T(v)', anonymous functions that write their parameters, and values whose type it sees, not from arithmetic or what only C sees

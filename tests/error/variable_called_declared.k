// v(1) of a variable of no function type as a declaration's value: the
// sentence of the variable first in kc as in kelvinc, where kc said 'y'
// needs a type; of a struct's, P, Kelvin's spelling (#881)
struct P { x:f64 }
let main():int32 {
    let p:P = {1.5}
    let y = p(1)
    println(y)
    return 0
}
// error: 'p' is a variable of P, not a function: what is called is a function or a variable of a function type

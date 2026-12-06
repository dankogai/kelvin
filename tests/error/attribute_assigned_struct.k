// let P.zero:P = {0.0}, an attribute written with '=': kelvinc's
// sentence in kc too, the type by Kelvin's spelling, P, where kelvinc
// said struct P and kc an assignment is a statement (#901)
struct P { x:f64 }
let P.zero:P = {0.0}
let main():int32 {
    let p:P = {1.0}
    println(p.zero.x)
    return 0
}
// error: an attribute is computed by its body: write 'let P.zero:P { ... }'

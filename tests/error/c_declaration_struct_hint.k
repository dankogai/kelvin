// struct P p, a C declaration: the hint spells the type as Kelvin does,
// no struct before it (#887)
struct P { x:f64 }
let main():int32 {
    struct P p
    return 0
}
// error: declarations are written 'var name:type', as in 'var p:P'

// .count of a struct with no field count: kelvinc's sentence in kc
// too, the struct by its Kelvin name, where kelvinc said struct P and
// kc P has no member 'count' (#884)
struct P { x:float64 }
let main():int32 {
    let p:P = {1.0}
    println(p.count)
    return 0
}
// error: '.count' is a property of arrays, and this is P

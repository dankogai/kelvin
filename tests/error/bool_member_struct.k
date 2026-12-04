// p.bool of a struct with no field bool: kelvinc's sentence of a
// converter in kc too, as of p.f64, where kc said point has no member
// 'bool' (#872)
struct point { x:float64 }
let main():int32 {
    let p:point = {1.0}
    println(p.bool)
    return 0
}
// error: '.bool' converts a number or reads text, and point is a struct with no field 'bool'

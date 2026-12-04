// a designator of bool, which no field of point is: kc's sentence in
// both, where kelvinc's C said expected a field designator (#872)
struct point { x:float64 }
let main():int32 {
    let p:point = {.bool = 1.0}
    println(p.x)
    return 0
}
// error: 'bool' is no member of point

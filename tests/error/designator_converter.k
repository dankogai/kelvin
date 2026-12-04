// a designator of a number's word, {.f64 = 1.0}, which no field of
// point is: kc's sentence in both, where kelvinc's C gave C's error
// (#872)
struct point { x:float64 }
let main():int32 {
    let p:point = {.f64 = 1.0}
    println(p.x)
    return 0
}
// error: 'f64' is no member of point

// p^.f64 of a parameter const point^, a struct with no field f64: the
// struct's name, point, not const point, in both, as of a let's
// reference (#874, #876)
struct point { x:float64 }
let half(p:const point^):float64 {
    return p^.f64 / 2.0
}
let main():int32 {
    let p:point = {1.0}
    println(half(&p))
    return 0
}
// error: '.f64' converts a number or reads text, and point is a struct with no field 'f64'

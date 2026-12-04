// p.x(1), a field called as a method: what it is, and how it is read,
// where C's error came of kelvinc's C and kc said this method is not
// known (#882)
struct point { x:float64; y:float64 }
let main():int32 {
    let p:point = {1.0, 2.0}
    println(p.x(1))
    return 0
}
// error: 'x' is a field of point, an f64, not a method: read it, 'p.x'

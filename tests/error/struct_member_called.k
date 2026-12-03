// a struct's member it has not, called, names its fields in both
// compilers (#854), where kc said this method is not known
struct point { x: float64; y: float64 }
let main():int32 {
    let p:point = {1.0, 2.0}
    println(p.radius())
    return 0
}
// error: point has no member 'radius': its fields are x and y

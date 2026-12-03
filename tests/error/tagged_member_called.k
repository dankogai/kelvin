// an enum of values, a member it has not, called, names its cases as
// its fields in both compilers (#854)
enum shape { circle: float64; square: float64 }
let main():int32 {
    let s = shape.circle(1.0)
    println(s.area())
    return 0
}
// error: shape has no member 'area': its fields are circle and square

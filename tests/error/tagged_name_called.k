// an enum with values' name called names its first case, in both
// compilers, where it was C's error (#859)
enum shape { circle: float64; square: float64 }
let main():int32 {
    let s:shape = shape(1.0)
    println(s.circle)
    return 0
}
// error: 'shape' is an enum with values, not a function: a value of it is a case, 'shape.circle(v)'

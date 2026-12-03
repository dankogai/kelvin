// an enum of values, a case it has not, read, names its cases in kc
// too (#854), where kc said this is no case of a value of this enum
enum shape { circle: float64; square: float64 }
let main():int32 {
    let s = shape.circle(1.0)
    println(s.area)
    return 0
}
// error: shape has no case 'area': the cases are circle, square

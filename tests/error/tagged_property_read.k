// .oct of an enum with values is a property of integers, in kc too
// (#854), where kc said this is no case of a value of this enum
enum shape { circle: float64; square: float64 }
let main():int32 {
    let s = shape.circle(1.0)
    println(s.oct)
    return 0
}
// error: '.oct' is a property of integers

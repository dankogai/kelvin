// s.circle(), a case of an enum with values called as a method, where
// C's error came of kelvinc's C (#882)
enum shape { none; circle: float64 }
let main():int32 {
    let s = shape.circle(1.0)
    println(s.circle())
    return 0
}
// error: 'circle' is a case of shape, not a method: read it, 's.circle'

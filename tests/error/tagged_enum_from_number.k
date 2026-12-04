// an f64 variable where an enum with values goes: its sentence in both
// compilers, where kc's C refused it (#887)
enum fig { circle: f64; square: f64 }
let main():int32 {
    let d:f64 = 1
    var f:fig = d
    println(f)
    return 0
}
// error: 'f' is a fig, and this is f64

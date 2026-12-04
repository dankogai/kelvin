// arithmetic where an enum with values goes: kelvinc's sentence in kc
// too, where kc's C was C's error (#888)
enum fig { circle: f64; square: f64 }
let main():int32 {
    let d:f64 = 1
    var f:fig = d + 1
    println(f.case)
    return 0
}
// error: 'f' is a fig, and this is a number

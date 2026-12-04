// a case of an enum with values read without its value: kelvinc's
// sentence in kc too, where kc's C was C's error (#888)
enum fig { circle: f64; square: f64 }
let main():int32 {
    println(fig.circle)
    return 0
}
// error: case 'circle' of fig carries a value: write fig.circle(value)

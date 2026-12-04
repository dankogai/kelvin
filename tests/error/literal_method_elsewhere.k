// 1.floor(), a literal's method of another type: kc's sentence in
// kelvinc too, where C's error of kelvinc's C came (#886)
let main():int32 {
    println(1.floor())
    return 0
}
// error: i64 has no method 'floor': it is a method of 'f64', 'f32'

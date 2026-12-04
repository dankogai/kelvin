// r.len() of a P^, another type's method called: the pointer's
// sentence in kelvinc too, as of r.nosuch(), where C's error of
// kelvinc's C came (#886)
struct P { x:f64 }
struct R { y:f64 }
let R.len():f64 { return .y }
let main():int32 {
    var p:P = {1.0}
    let r := &p
    println(r.len())
    return 0
}
// error: '.len' of P^, a pointer: its member is 'r^.len'

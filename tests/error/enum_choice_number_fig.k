// var f:fig = c ? red : 1, a choice of a plain enum's enumerator and a
// number where an enum with values goes: kelvinc's sentence in kc
// (#897), a number, as of c ? 1 : red, where C's error of kc's C came
enum color { red, green }
enum fig { circle: f64; square: f64 }
let main():int32 {
    let c = true
    var f:fig = c ? red : 1
    return 0
}
// error: 'f' is a fig, and this is a number

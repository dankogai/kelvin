// var c:color = fig.circle(1.0), an enum with values where a plain enum
// goes: kelvinc's sentence in kc (#897), where C's error of kc's C came
enum color { red, green }
enum fig { circle: f64; square: f64 }
let main():int32 {
    var c:color = fig.circle(1.0)
    println(c)
    return 0
}
// error: 'c' is a color, and this is fig

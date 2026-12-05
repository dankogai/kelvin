// a C enum's variable where an enum with values goes: the enum with
// values' sentence, of the variable's own type, in both compilers, where
// kc's C refused it before #887 (#892)
enum color { red, green }
enum fig { circle: f64; square: f64 }
let main():int32 {
    var c:color = red
    var f:fig = c
    println(f)
    return 0
}
// error: 'f' is a fig, and this is color

// a plain enum's enumerator where an enum with values goes: the plain
// enum, as kc says it, where kelvinc said a number (#893)
enum color { red, green }
enum fig { circle: float64; square: float64 }
let main():int32 {
    var f:fig = green
    println(f.is(circle))
    return 0
}
// error: 'f' is a fig, and this is color

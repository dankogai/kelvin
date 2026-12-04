// true where an enum with values goes: kelvinc's sentence in kc too,
// where C's error came (#884)
enum fig { circle: float64; square: float64 }
let main():int32 {
    var f:fig = true
    return 0
}
// error: 'f' is a fig, and this is a bool

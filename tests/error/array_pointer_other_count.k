// a pointer to an array is given an array of its count (#798): kelvinc
// built this, a pointer to three where two are
let main():int32 {
    var v:[float64](2)
    let r:[float64](3)^ := &v
    return 0
}
// error: 'r' is a [f64](3)^, and this is [f64](2)^

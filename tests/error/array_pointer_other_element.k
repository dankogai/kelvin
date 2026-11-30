// a pointer to an array is given an array of its elements (#798), the
// user's answer, kelvinc follows kc: kelvinc built this, C warning of
// incompatible pointer types
let main():int32 {
    var v:[float64](2)
    let r:[int64](2)^ := &v
    return 0
}
// error: 'r' is a [i64](2)^, and this is [f64](2)^

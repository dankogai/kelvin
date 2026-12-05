// a.size of an array parameter, the pointer C makes of it, whose size
// is the pointer's: refused in both, as a.count is, the user's answer,
// where kelvinc gave 8 (#893)
let total(a:[float64](2)):uint64 { return a.size }
let main():int32 {
    var a:[float64](2) = [1.0, 2.0]
    println(total(a))
    return 0
}
// error: '.size' is a property of arrays, and this is f64^, a pointer: an array passed to a function is one, so its count is passed beside it

// q.size of a pointer to an array: the arrays' sentence, as q.count's,
// in kelvinc as in kc, where kelvinc gave the pointer's 8; q^.size is
// the array's (#898)
let main():int32 {
    var a:[float64](2) = [1.0, 2.0]
    let q := &a
    println(q.size)
    return 0
}
// error: '.size' is a property of arrays, and this is [f64](2)^, a pointer: an array passed to a function is one, so its count is passed beside it

// a.size of an array parameter returned where a cstr goes: the sentence
// of its .size first, in kc as in kelvinc, where kc said i64 and
// kelvinc u64 (#893)
let name(a:[float64](2)):cstr { return a.size }
let main():int32 {
    var a:[float64](2) = [1.0, 2.0]
    println(name(a))
    return 0
}
// error: '.size' is a property of arrays, and this is f64^, a pointer: an array passed to a function is one, so its count is passed beside it

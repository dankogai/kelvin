// a list of braces given where a fixed array parameter goes is
// kelvinc's sentence in kc too, where kc said 'a' of 'first' is a
// point^, and this is not one (#865)
struct point { x:int32; y:int32 }
let first(a:[point](1)):int32 { return a[0].x }
let main():int32 {
    println(first([{1, 2}]))
    return 0
}
// error: an array is not a value here: write a compound literal, as in '([i32])[1, 2, 3]' (#48)

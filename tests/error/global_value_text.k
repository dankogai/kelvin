// a global's value not of its type: kelvinc's sentence in kc too, as of
// a local's, where kc's C failed (#884)
let gx:float64 = "a"
let main():int32 {
    println(gx)
    return 0
}
// error: 'gx' is an f64, and this is text

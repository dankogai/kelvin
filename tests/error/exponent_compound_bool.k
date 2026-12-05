// x.exponent += true of an f64: the value given a bool in kelvinc as in
// kc, where kelvinc said a value kelvinc cannot see (#891)
let main():int32 {
    var x = 1.5
    x.exponent += true
    println(x)
    return 0
}
// error: '.exponent' is set with an integer, and this is a bool

// x.exponent += 2.0 of an f64: at its '+=' in kc as in kelvinc, where kc
// said it at the value, as x.sign += 2.0 (#888, #889)
let main():int32 {
    var x = 1.5
    x.exponent += 2.0
    println(x)
    return 0
}
// error: '.exponent' is set with an integer, and this is a floating-point number

// x.sign += 2.0 of an f64: the sentence at the '+=', in kc as in kelvinc,
// where kc said it at the value (#888)
let main():int32 {
    var x:f64 = -1
    x.sign += 2.0
    println(x)
    return 0
}
// error: '.sign' of a floating-point number is set with -1 or 1, an integer: -1 for negative, 1 for positive (#597)

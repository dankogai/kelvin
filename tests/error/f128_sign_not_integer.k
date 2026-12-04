// x.sign = 1.0 of an f128, as an f64's: set with -1 or 1, an integer,
// where both built it (#887)
let main():int32 {
    var x:f128 = 1
    x.sign = 1.0
    println(x)
    return 0
}
// error: '.sign' of a floating-point number is set with -1 or 1, an integer: -1 for negative, 1 for positive (#597)

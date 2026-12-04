// x.sign = +2 of an f128 is said at its +, in kc as in kelvinc, as an
// f64's (#885)
let main():i32 {
    var x:f128 = -1.5
    x.sign = +2
    return 0
}
// error: '.sign' of an f128 is -1 or 1, and this is 2

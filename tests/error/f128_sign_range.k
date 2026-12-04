// an f128's sign is -1 or 1, and a number written out that is neither
// is an error before it is built, as an f64's (#597), where the
// module's setter ended the program (#885)
let main():i32 {
    var x:f128 = 1.5
    x.sign = 2
    return 0
}
// error: '.sign' of an f128 is -1 or 1, and this is 2

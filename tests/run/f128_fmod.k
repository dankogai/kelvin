// f128's % (#823): C's fmod, exact, with no import: what is left of a
// when b is taken from it a whole number of times, toward zero, of a's
// sign and less than b in magnitude; an f128, an i64, a u64 or an f64 on
// either side, and a literal an f128
let main():i32 {
    let x = f128(7)
    println(x % 2, " ", x % f128(2.5), " ", -x % 3, " ", x % -3, " ", 7.5 % f128(2), " ", x % 0.1)
    var n:i64 = 3
    var u:u64 = 4
    var d = 2.5
    let ten = f128(10)
    println(ten % n, " ", ten % u, " ", ten % d, " ", n % ten, " ", u % f128(3), " ", d % f128(2))
    // exact however far apart the two are: 1e30 is no f64's here
    let big:f128 = 1e30
    println(big % 7, " ", big % 0.1, " ", f128.max % 3, " ", f128.max % f128.min, " ", f128.min % f128.max == f128.min)
    // a zero left has a's sign; a NaN of an infinity and by 0; by an infinity a itself
    println(f128(6) % 3, " ", f128(-6) % 3, " ", f128(-0.0) % 2, " ", f128.infinity % x, " ", x % f128.zero, " ", x % f128.infinity, " ", f128.nan % x)
    var r = f128(17)
    r %= 5
    r %= 0.75
    println(r, " ", (x % 2).typename, " ", f128.leastNonzeroMagnitude % 3 == f128.leastNonzeroMagnitude)
    return 0
}
// out: 1.0 2.0 -1.0 1.0 1.5 0.0999999999999999999999999999999996678
// out: 1.0 2.0 0.0 3.0 1.0 0.5
// out: 1.0 0.0999518517513903191036736005514353816 2.0 0.0 true
// out: 0.0 -0.0 -0.0 nan nan 7.0 nan
// out: 0.5 f128 true

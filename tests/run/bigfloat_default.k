// BigFloat.precision is 256 where a program sets no other (#834), some
// 77 decimal digits, where it was 128: every BigFloat and CBF made or
// reckoned with no precision written has that many significant bits.
// A program that wants the old one sets it
#import <BigNum>
let main():i32 {
    println(BigFloat.precision)
    let third = BigFloat(1) / 3
    println(third)
    println(third * 3, " ", third.mantissa.bits.count - 1, " ", third.exponent)
    println(sqrt(BigFloat(2)))
    println(exp(BigFloat(1)))
    println(BigFloat.pi())
    // its text is the shortest that reads back at the precision, and plain up to 2^256
    println(BigFloat("0.1"), " ", BigFloat("0.1") + BigFloat("0.2"), " ", BigFloat(third.string) == third, " ", BigFloat("1e40"), " ", BigFloat("1e80"))
    println(BigFloat(0.1))
    // a CBF's parts with it
    println(CBF(1, 1) / 3)
    println(exp(CBF(0, 1)))
    // an f128's functions do not ask it: they are reckoned to 180 bits whatever it is
    println(exp(f128(1)) == f128.e, " ", f128(sqrt(BigFloat(2))) == sqrt(f128(2)), " ", BigFloat(f128.pi) == BigFloat.pi())
    // a BigRat's functions keep their own, 128 bits after the point
    println(BigRat.precision, " ", sqrt(BigRat(2)) == sqrt(BigRat(2), 128))
    // the old precision, set: as it was
    BigFloat.precision = 128
    println(BigFloat(1) / 3, " ", sqrt(BigFloat(2)), " ", (BigFloat(1) / 3).mantissa.bits.count - 1)
    println(third == BigFloat(1) / 3, " ", third.round(128) == BigFloat(1) / 3)
    return 0
}
// out: 256
// out: 0.333333333333333333333333333333333333333333333333333333333333333333333333333335
// out: 1.0 256 -257
// out: 1.4142135623730950488016887242096980785696718753769480731766797379907324784621
// out: 2.71828182845904523536028747135266249775724709369995957496696762772407663035355
// out: 3.1415926535897932384626433832795028841971693993751058209749445923078164062862
// out: 0.1 0.3 true 10000000000000000000000000000000000000000.0 1e+80
// out: 0.1000000000000000055511151231257827021181583404541015625
// out: (0.333333333333333333333333333333333333333333333333333333333333333333333333333335+0.333333333333333333333333333333333333333333333333333333333333333333333333333335.i)
// out: (0.540302305868139717400936607442976603732310420617922227670097255381100394774475+0.84147098480789650665250232163029899962256306079837106567275170999191040439124.i)
// out: true true false
// out: 128 true
// out: 0.333333333333333333333333333333333333334 1.41421356237309504880168872420969807857 128
// out: false true

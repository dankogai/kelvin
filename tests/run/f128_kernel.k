// An f128's functions with no import (#835): exp, log, pow and their kin are the prelude's own,
// reckoned in a working number of 256 bits of modules/f128.k and rounded once, where they were
// BigFloat's, with #import <BigNum>, at 180 bits. Each result here is the nearest f128; the
// sines and their inverses are #836's. At a 0, an infinity and a NaN pow is C's (#885).
let main():i32 {
    let x = f128("0.5")
    println(exp(x), " ", x.exp() == exp(x), " ", exp(f128(1)) == f128.e)
    println(log(x), " ", log(f128(2)) == f128.ln2, " ", x.log() == -f128.ln2)
    println(expm1(x), " ", log1p(x), " ", x.expm1() == expm1(x), " ", x.log1p() == log1p(x))
    println(log2(f128(10)), " ", log10(f128(2)), " ", log2(f128(1024)), " ", log10(f128("1e30")))
    println(cbrt(f128(2)), " ", cbrt(f128(-27)), " ", f128(8).cbrt())
    println(sinh(x), " ", cosh(x), " ", tanh(x))
    println(asinh(x), " ", acosh(f128(2)), " ", atanh(x))
    println(x.sinh() == sinh(x), " ", x.cosh() == cosh(x), " ", x.tanh() == tanh(x), " ", x.asinh() == asinh(x), " ", f128(2).acosh() == acosh(f128(2)), " ", x.atanh() == atanh(x))
    println(pow(f128(2), x), " ", f128(2) ** x, " ", f128(2) ** 0.5, " ", 2 ** x, " ", x.pow(x))
    println(f128(3) ** 4, " ", f128(-2) ** 3, " ", f128(2) ** -1, " ", pow(f128(-8), f128(101)), " ", pow(f128(10), f128(100)))
    println(hypot(f128(3), f128(4)), " ", f128("3e4000").hypot(f128("4e4000")))
    var y = f128(3)
    y **= 2
    println(y)
    // what is small keeps its bits
    let t = f128("1e-40")
    println(expm1(t), " ", log1p(t), " ", sinh(t), " ", tanh(t), " ", asinh(t), " ", atanh(t))
    println(exp(t) == f128(1), " ", cosh(t) == f128(1), " ", exp(f128("1e-30")))
    // by the middle of two f128s, where BigFloat's 180 bits gave either: the nearest now
    let d = f128(1, -112, 1)                             // 2^-112
    println(log(f128(1) - d).hex, " ", log(f128(1) + d).hex, " ", expm1(d).hex, " ", cosh(f128(1, -56, 1)).hex)
    // the ends
    let z = f128.zero
    println(exp(z), " ", exp(-f128.infinity), " ", exp(f128.infinity), " ", exp(f128(12000)), " ", exp(f128(-12000)), " ", exp(f128.nan))
    println(exp(f128("11356.5")), " ", exp(f128("-11432.7")), " ", exp(f128("-11433.5")))
    println(log(z), " ", log(-z), " ", log(f128(-1)), " ", log(f128.infinity), " ", log(f128(1)), " ", log(f128.leastNonzeroMagnitude))
    println(expm1(-z), " ", expm1(-f128.infinity), " ", expm1(f128("1e4000")), " ", expm1(f128(-200)), " ", log1p(-z), " ", log1p(f128(-1)), " ", log1p(f128(-2)))
    println(log2(z), " ", log10(f128(-1)), " ", log2(f128.leastNonzeroMagnitude), " ", cbrt(-z), " ", cbrt(-f128.infinity), " ", cbrt(f128.leastNonzeroMagnitude))
    println(sinh(-z), " ", sinh(-f128.infinity), " ", cosh(-f128.infinity), " ", tanh(-f128.infinity), " ", tanh(f128(600)), " ", sinh(f128(12000)), " ", cosh(f128("11357")))
    println(asinh(-z), " ", asinh(f128.infinity), " ", asinh(f128("-1e4000")), " ", acosh(f128(1)), " ", acosh(x), " ", acosh(f128.infinity), " ", acosh(f128("1e4000")))
    println(atanh(f128(1)), " ", atanh(f128(-1)), " ", atanh(f128(2)), " ", atanh(-z))
    println(pow(z, z), " ", pow(f128.nan, z), " ", pow(z, f128(-1)), " ", pow(-z, f128(3)), " ", pow(f128(1), f128.infinity), " ", pow(x, f128.infinity), " ", pow(x, -f128.infinity))
    println(pow(f128(-2), x), " ", pow(f128.infinity, f128(-1)), " ", pow(-f128.infinity, f128(2)), " ", pow(f128(2), f128(20000)), " ", pow(f128(2), f128(-20000)), " ", pow(f128(2), f128("-16445.5")))
    println(hypot(f128.infinity, f128.nan), " ", hypot(f128.nan, f128(1)), " ", hypot(z, f128(-3)))
    return 0
}
// out: 1.64872127070012814684865078781416358 true true
// out: -0.693147180559945309417232121458176575 true true
// out: 0.648721270700128146848650787814163576 0.405465108108164381978013115464349132 true true
// out: 3.32192809488736234787031942948939029 0.30102999566398119521373889472449302 10.0 30.0
// out: 1.25992104989487316476721060727822834 -3.0 2.0
// out: 0.521095305493747361622425626411491546 1.12762596520638078522622516140267203 0.462117157260009758502318483643672557
// out: 0.481211825059603447497758913424368423 1.31695789692481670862504634730796848 0.549306144334054845697622618461262805
// out: true true true true true true
// out: 1.41421356237309504880168872420969798 1.41421356237309504880168872420969798 1.41421356237309504880168872420969798 1.41421356237309504880168872420969798 0.707106781186547524400844362104848992
// out: 81.0 -8.0 0.5 -1.62962878106758886901475655072750253e+91 9.99999999999999999999999999999999963e+99
// out: 5.0 5.00000000000000000000000000000000034e+4000
// out: 9.0
// out: 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41 9.99999999999999999999999999999999956e-41
// out: true true 1.00000000000000000000000000000099994
// out: -0x1.0000000000000000000000000001p-112 +0x1.ffffffffffffffffffffffffffffp-113 +0x1.0000000000000000000000000001p-112 +0x1.0000000000000000000000000001p0
// out: 1.0 0.0 inf inf 0.0 nan
// out: 1.16220766207028327431422236902680412e+4932 6.47517511943802511092443895822764655e-4966 0.0
// out: -inf -inf nan inf 0.0 -11432.7695961557379335278266113311651
// out: -0.0 -1.0 inf -1.0 -0.0 -inf nan
// out: -inf nan -16494.0 -0.0 -inf 8.65134914723602228708947890576641962e-1656
// out: -0.0 -inf inf -1.0 1.0 inf 9.58078246712971282992836740942155106e+4931
// out: -0.0 inf -9211.03351915674268138138305085891452 0.0 nan inf 9211.03351915674268138138305085891452
// out: inf -inf nan -0.0
// out: 1.0 1.0 inf -0.0 1.0 0.0 inf
// out: nan 0.0 inf inf 0.0 2.57754530777212782541930815645519614e-4951
// out: inf nan 3.0

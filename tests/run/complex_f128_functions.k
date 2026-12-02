// cf128's functions, with #import <BigNum> (#833): exp, log, sqrt, the
// sines and their inverses, pow and arg, each part the nearest f128, by
// CBF at 180 bits; a cf128 of a cf64 and of a CBF, and those of a cf128.
// A zero's sign is kept; a literal beside a cf128 in pow is an f128
#import <BigNum>
let close(a:cf128, b:cf128):bool { abs(a - b) < 1e-33 }
let main():i32 {
    let z = cf128(1, 2)
    println(exp(z))
    println(log(z))
    println(sqrt(z))
    // e to the i pi is -1, i squared is -1, and i to the i is e to the -pi/2
    let i = cf128(0, 1)
    println(exp(i * f128.pi).real, " ", close(exp(i * f128.pi), cf128(-1, 0)), " ", pow(i, 2), " ", i ** 2, " ", pow(i, i).real == exp(-f128.pi / 2), " ", arg(i) * 2 == f128.pi)
    // each inverse gives its number back
    let t = cf128(0.5, 0.25)
    println(close(asin(sin(t)), t), " ", close(acos(cos(t)), t), " ", close(atan(tan(t)), t), " ", close(asinh(sinh(t)), t), " ", close(acosh(cosh(t)), t), " ", close(atanh(tanh(t)), t), " ", close(log(exp(t)), t), " ", close(sqrt(t) * sqrt(t), t))
    // on a branch cut the sign of the zero says which side: below it the conjugate
    println(sqrt(cf128(-4, 0)), " ", sqrt(cf128(-4, -0.0)), " ", log(cf128(-1, 0)).imag == f128.pi, " ", log(cf128(-1, -0.0)).imag == -f128.pi)
    println(asin(cf128(-0.0, 1)).real.sign, " ", atan(cf128(0, 2)).real > 1.5, " ", atan(cf128(-0.0, 2)).real < -1.5, " ", exp(cf128(1, -0.0)).imag.sign, " ", sin(cf128(0, -0.0)))
    // pow: a literal beside a cf128 is an f128, and beside an f128 still
    let two = cf128(2, 0)
    let x = f128(2)
    println(pow(two, 0.5).real == sqrt(x), " ", pow(2, cf128(0.5, 0)).real == sqrt(x), " ", pow(two, 2), " ", two ** 0.5 == pow(two, f128(0.5)), " ", 2 ** two, " ", two ** two)
    println(pow(x, 0.5) == sqrt(x), " ", pow(x, cf128(1, 0)), " ", pow(cf128(1, 1), x), " ", atan2(1.0, x) == atan2(f128(1), x))
    // to and from a cf64, a ci64 and a CBF
    println(cf128(cf64(1.5, -2.0)), " ", cf64(cf128(0.1, 0.2)), " ", cf128(ci64(3, -4)), " ", CBF(cf128(1.5, 2)), " ", cf128(CBF(1, 2)), " ", cf128(sqrt(CBF(2, 0), 200)).real == sqrt(x))
    // as methods; a cf64's are its own still
    println(z.exp() == exp(z), " ", z.log() == log(z), " ", z.sqrt() == sqrt(z), " ", z.sin() == sin(z), " ", z.pow(z) == pow(z, z), " ", z.arg() == arg(z), " ", z.arg().typename)
    println(exp(cf64(1.0, 2.0)).typename, " ", exp(z).typename, " ", sqrt(x).typename, " ", exp(z) == cf128(exp(cf64(1.0, 2.0))))
    return 0
}
// out: (-1.13120438375681363843125525551079473+2.47172667200481892761693089355166459.i)
// out: (0.804718956217050187300379666613093801+1.10714871779409050301706546017853705.i)
// out: (1.27201964951406896425242246173749152+0.786151377757423286069558585842958935.i)
// out: -1.0 true (-1.0+0.0.i) (-1.0+0.0.i) true true
// out: true true true true true true true true
// out: (0.0+2.0.i) (0.0-2.0.i) true true
// out: -1 true true -1 (0.0-0.0.i)
// out: true true (4.0+0.0.i) true (4.0+0.0.i) (4.0+0.0.i)
// out: true (2.0+0.0.i) (0.0+2.0.i) true
// out: (1.5-2.0.i) (0.10000000000000001+0.20000000000000001.i) (3.0-4.0.i) (1.5+2.0.i) (1.0+2.0.i) true
// out: true true true true true true f128
// out: cf64 cf128 f128 false

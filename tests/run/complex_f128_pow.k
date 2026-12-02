// A cf128's pow with no import (#842): z ** w and pow(z, w), e^(w log z) in f128's working number,
// each part the nearest f128, where it was CBF's with #import <BigNum>. On an axis and on a
// diagonal a real w's angle is counted in eighths of a turn, so a part that is 0 is 0 exactly.
let main():i32 {
    let z = cf128(f128(1), f128(2))
    let w = cf128(f128("0.5"), f128("-0.25"))
    println(pow(z, w))
    println(z ** w == pow(z, w), " ", z.pow(w) == pow(z, w), " ", z ** 2, " ", z ** -1, " ", z ** 0.5)
    println(pow(z, f128("1.5")), " ", pow(f128(2), w), " ", 2 ** w == pow(f128(2), w), " ", z ** f128(3))
    // exact where the angle is whole eighths of a turn
    let i = cf128(f128(0), f128(1))
    println(i ** 2, " ", i ** i, " ", cf128(f128(-1), f128(0)) ** 0.5, " ", cf128(f128(1), f128(1)) ** 2, " ", cf128(f128(1), f128(-1)) ** 0.5)
    println(cf128(f128(-8), f128(0)) ** (f128(1) / 3), " ", cf128(f128(0), f128(-4)) ** 0.5, " ", cf128(f128(-2), f128(-2)) ** 4)
    // a great w by the unit circle: an angle of 2^100, its quarter turns by 2/pi's bits
    println(pow(cf128(f128("0.6"), f128("0.8")), cf128(f128(1, 100, 1), f128(0))))
    // the ends, as CBF's were: a zero read with no sign, and NaN beside an infinity or a NaN
    let o = f128.zero
    println(pow(cf128(o, o), cf128(o, o)), " ", pow(cf128(o, o), cf128(f128(2), o)), " ", pow(cf128(o, o), cf128(f128(-1), o)), " ", pow(cf128(-o, -o), cf128(f128(1), f128(1))), " ", pow(cf128(o, o), i))
    println(pow(z, cf128(o, o)), " ", pow(cf128(f128.infinity, o), cf128(o, o)), " ", pow(z, cf128(f128.nan, o)), " ", pow(cf128(f128(-1), -o), cf128(f128("0.5"), o)))
    // past the greatest an infinity, and below the least a zero with its sign, as exp of a cf128 gives
    println(pow(cf128(f128(10), o), cf128(f128(5000), o)), " ", pow(cf128(f128("0.1"), o), cf128(f128(5000), f128(1))))
    return 0
}
// out: (1.8510005834756954536083675168381843+0.680695408155720575788844025105430337.i)
// out: true true (-3.0+4.0.i) (0.20000000000000000000000000000000001-0.400000000000000000000000000000000019.i) (1.27201964951406896425242246173749152+0.786151377757423286069558585842958935.i)
// out: (-0.300283106000777607886694709948426349+3.33019067678556121457440350931794188.i) (1.39303341836556235078545439935709111-0.243839896892932871525425030115826389.i) true (-11.0-2.0.i)
// out: (-1.0+0.0.i) (0.207879576350761908546955619834978781+0.0.i) (0.0+1.0.i) (0.0+2.0.i) (1.09868411346780996603980119524067839-0.45508986056222734130435775782246857.i)
// out: (1.0+1.73205080756887729352744634150587232.i) (1.41421356237309504880168872420969798-1.41421356237309504880168872420969798.i) (-64.0+0.0.i)
// out: (-0.86026384838370437568558570374045184+0.509896990068750247675423008769318279.i)
// out: (1.0+0.0.i) (0.0+0.0.i) (inf+0.0.i) (0.0+0.0.i) (nan+nan.i)
// out: (1.0+0.0.i) (nan+nan.i) (nan+nan.i) (0.0+1.0.i)
// out: (inf+0.0.i) (-0.0-0.0.i)

// An f128's lgamma and tgamma (#841), with no import, each the nearest f128: Stirling's series
// from 64, the product of what is below it moved up, a series of zeta(k) by 1 and by 2 where
// lgamma is 0, and below 0 Euler's reflection, the sine of pi x of x less its whole part.
let main():i32 {
    let x = f128("0.5")
    println(tgamma(x), " ", tgamma(x) * tgamma(x) == f128.pi, " ", lgamma(x), " ", x.tgamma() == tgamma(x), " ", x.lgamma() == lgamma(x))
    println(tgamma(f128(5)), " ", tgamma(f128(31)), " ", lgamma(f128(100)), " ", tgamma(f128("1755.5")))
    println(tgamma(f128("-0.5")), " ", tgamma(f128("-1.5")), " ", tgamma(f128("-2.5")), " ", lgamma(f128("-0.5")))
    // by 1 and by 2, where lgamma is 0, every bit kept
    let d = f128(1, -112, 1)
    println(lgamma(f128(1)), " ", lgamma(f128(2)), " ", lgamma(f128(1) + d), " ", lgamma(f128(2) - d))
    println(tgamma(f128(1) + d), " ", tgamma(f128(2) + d))
    // the least and the greatest
    println(tgamma(f128.leastNonzeroMagnitude), " ", tgamma(f128("1e-4931")), " ", tgamma(f128(1756)), " ", lgamma(f128("1e4928")), " ", lgamma(f128.greatestFiniteMagnitude))
    println(tgamma(f128("-1755.5")), " ", tgamma(f128("-1800.5")), " ", tgamma(f128("-1801.5")))
    // by a whole number below 0, a pole
    println(tgamma(f128(-3) + f128(1, -110, 1)), " ", lgamma(f128(-3) + f128(1, -110, 1)))
    // the ends
    let inf = f128.infinity
    println(tgamma(f128.zero), " ", tgamma(-f128.zero), " ", tgamma(f128(-2)), " ", tgamma(inf), " ", tgamma(-inf), " ", tgamma(f128.nan))
    println(lgamma(f128.zero), " ", lgamma(-f128.zero), " ", lgamma(f128(-2)), " ", lgamma(inf), " ", lgamma(-inf), " ", lgamma(f128.nan))
    return 0
}
// out: 1.77245385090551602729816748334114514 true 0.572364942924700087071713675676529328 true true
// out: 24.0 265252859812191058636308480000000.0 359.134205369575398776044010460286885 8.29107588937943269046579679118932531e+4931
// out: -3.54490770181103205459633496668229028 2.36327180120735470306422331112152698 -0.945308720482941881225689324448610793 1.265512123484645396488945797134706
// out: 0.0 0.0 -1.11167693340325054813747821932119543e-34 -8.14253010983985304918499723263731513e-35
// out: 0.999999999999999999999999999999999904 1.0
// out: inf 9.99999999999999999999999999999999981e+4930 inf 1.13461393382746571308406618886845468e+4932 inf
// out: 2.15843089432763862504501316321571946e-4935 -0.0 0.0
// out: -216345702438951151188770680384170.875 74.4544303923659290350830560020187218
// out: inf -inf nan inf nan nan
// out: inf inf inf inf inf nan

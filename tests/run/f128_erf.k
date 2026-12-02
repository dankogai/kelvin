// An f128's erf and erfc (#840), with no import, each the nearest f128: below 2.5 of a series
// whose terms are all above 0, past it of Laplace's continued fraction, so that erfc far out
// keeps every bit where 1 - erf(x) would keep none.
let main():i32 {
    let x = f128("0.5")
    println(erf(x), " ", erfc(x), " ", x.erf() == erf(x), " ", x.erfc() == erfc(x))
    println(erf(f128(1)), " ", erfc(f128(1)), " ", erf(f128(-1)), " ", erfc(f128(-1)))
    println(erfc(f128(3)), " ", erfc(f128(10)), " ", erfc(f128(100)), " ", erfc(f128("106.5")))
    println(f128(1) - erf(f128(10)), " ", erf(f128(10)))
    // by 2.5, where the two ways meet
    println(erfc(f128(5) / 2 - f128(1, -110, 1)), " ", erfc(f128(5) / 2))
    // what is small keeps its bits
    let t = f128("1e-40")
    println(erf(t), " ", erf(f128.leastNonzeroMagnitude) == f128.leastNonzeroMagnitude, " ", erfc(t) == f128(1))
    // odd, and erfc(-x) is 2 - erfc(x)
    println(erf(-x) == -erf(x), " ", erfc(-x), " ", erfc(f128(-30)))
    // the ends
    let inf = f128.infinity
    println(erf(f128.zero), " ", erf(-f128.zero), " ", erf(inf), " ", erf(-inf), " ", erf(f128.nan))
    println(erfc(f128.zero), " ", erfc(inf), " ", erfc(-inf), " ", erfc(f128.nan), " ", erfc(f128(107)), " ", erfc(f128(1000)))
    return 0
}
// out: 0.520499877813046537682746653891964513 0.479500122186953462317253346108035487 true true
// out: 0.842700792949714869341220635082609264 0.157299207050285130658779364917390736 -0.842700792949714869341220635082609264 1.84270079294971486934122063508260917
// out: 2.2090496998585441372776129582320379e-05 2.08848758376254475700078629495778865e-45 6.4059614249217320390213391485863938e-4346 7.0383189874810421427007566144321149e-4929
// out: 0.0 1.0
// out: 0.000406952017444958939564215739974914413 0.00040695201744495893956421573997491272
// out: 1.12837916709551257389615890312154518e-40 true true
// out: true 1.52049987781304653768274665389196461 2.0
// out: 0.0 -0.0 1.0 -1.0 nan
// out: 1.0 0.0 2.0 nan 0.0 0.0

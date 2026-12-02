// cf128 (#832): a complex number of two f128s, the prelude's with no
// import, as f128 is, complexFloat128 by its long name. Its makers,
// + - * /, conj, norm, abs, its text and x.i of an f128; a literal in
// cf128(...) and beside a cf128 is an f128, exactly
let main():i32 {
    // making one, and showing it: both parts always, each an f128's text
    let z = cf128(1.5, -2)
    println(z, " ", z.typename, " ", z.real, " ", z.imag.typename, " ", sizeof(cf128), " ", z.dec, " ", z.hex)
    // each literal is the f128's, not the f64's made one
    let t = cf128(0.1, 0.2)
    println(t, " ", t.real == f128(0.1), " ", cf128(0.1).real == f128(0.1), " ", cf128(f128(0.1), 0.2) == t, " ", (cf128){0.1, 0.2} == t)
    // of variables: f64s and i64s as they are, exactly
    var d = 0.5
    var n:i64 = 3
    println(cf128(d, d), " ", cf128(n, n), " ", cf128(d), " ", cf128(n), " ", cf128(d, 0.25), " ", cf128(n, 2))
    // x.i of an f128, z.i, the conjugate, the norm and the magnitude, an f128, the nearest
    let x:f128 = 2
    let w = 1 + x.i
    println(w, " ", (x.i).typename, " ", w.i, " ", -w, " ", w.conj(), " ", conj(w))
    println(norm(cf128(3, 4)), " ", abs(cf128(3, 4)), " ", w.abs() == sqrt(f128(5)), " ", w.norm().typename)
    let named:complexFloat128 = complexFloat128(3)
    println(named, " ", named.typename)
    // + - * /, with a cf128, an f128, an i64 or an f64 on either side; a literal there is an f128
    let a = cf128(7, 3)
    let b = cf128(2, -1)
    println(a + b, " ", a - b, " ", a * b, " ", a / b, " ", a == cf128(7, 3), " ", a != a)
    println(a + 1, " ", 1 + a, " ", a - x, " ", x - a, " ", a * n, " ", n * a, " ", a * d, " ", a / 2)
    let u = cf128(1, 1)
    println(u * 0.1, " ", (u * 0.1).real == f128(0.1), " ", (0.1 * u).real == f128(0.1), " ", (u + 0.1).real == f128(1) + f128(0.1))
    var v = cf128(1, 2)
    v += 1
    v *= v
    v -= cf128(0, 1)
    v /= 2
    println(v)
    // by 0 an infinity or a NaN, by an infinity 0; abs with no overflow, and of the least
    println(cf128(1) / cf128(0), " ", cf128(0) / cf128(0), " ", cf128(1, 1) / cf128(f128.infinity, 0))
    println(abs(cf128(f128.max, f128.max)), " ", abs(cf128(f128.max / 2, f128.max / 2)) < f128.max, " ", abs(cf128(f128.min, f128.min)), " ", abs(cf128(f128.nan, f128.infinity)))
    // of text: what print writes, .dec and .hex; a part alone; text that is none is NaNs
    println(cf128("(1.5-2.0.i)"), " ", cf128("1.5"), " ", cf128("2.0.i"), " ", cf128(" ( 1.5 + 2.i ) "), " ", cf128("{real: 1.5, imag: -2.0}"))
    println(cf128("abc"), " ", cf128("1.5+2.0"), " ", cf128("(nan+inf.i)"), " ", cf128("1e4000-0x1p-16494.i"))
    let k = cf128(0.1, -0.0)
    let s = $"(0.1-0.2.i)"
    println(cf128(k.hex) == k, " ", cf128(k.dec) == k, " ", cf128(k.cstr).imag.sign, " ", `${k}`, " ", k.string.typename, " ", cf128(&s) == cf128(0.1, -0.2))
    // in an array, and by the prelude's name
    let zs = [cf128(1, 2), f128(3).i]
    println(zs, " ", zs[1] * zs[0], " ", Kelvin.cf128(0.1, 0.2) == t)
    return 0
}
// out: (1.5-2.0.i) cf128 1.5 f128 32 (+1.5-2.0.i) (+0x1.8p0-0x1p+1.i)
// out: (0.100000000000000000000000000000000005+0.20000000000000000000000000000000001.i) true true true true
// out: (0.5+0.5.i) (3.0+3.0.i) (0.5+0.0.i) (3.0+0.0.i) (0.5+0.25.i) (3.0+2.0.i)
// out: (1.0+2.0.i) cf128 (-2.0+1.0.i) (-1.0-2.0.i) (1.0-2.0.i) (1.0-2.0.i)
// out: 25.0 5.0 true f128
// out: (3.0+0.0.i) cf128
// out: (9.0+2.0.i) (5.0+4.0.i) (17.0-1.0.i) (2.20000000000000000000000000000000015+2.60000000000000000000000000000000008.i) true false
// out: (8.0+3.0.i) (8.0+3.0.i) (5.0+3.0.i) (-5.0-3.0.i) (21.0+9.0.i) (21.0+9.0.i) (3.5+1.5.i) (3.5+1.5.i)
// out: (0.100000000000000000000000000000000005+0.100000000000000000000000000000000005.i) true true true
// out: (0.0+3.5.i)
// out: (inf+nan.i) (nan+nan.i) (0.0+0.0.i)
// out: inf true 4.75473186308633355902452847925549301e-4932 inf
// out: (1.5-2.0.i) (1.5+0.0.i) (0.0+2.0.i) (1.5+2.0.i) (1.5-2.0.i)
// out: (nan+nan.i) (nan+nan.i) (nan+inf.i) (1.00000000000000000000000000000000004e+4000-6.47517511943802511092443895822764655e-4966.i)
// out: true true -1 (0.100000000000000000000000000000000005-0.0.i) String true
// out: [(1.0+2.0.i), (0.0+3.0.i)] (-6.0+3.0.i) true

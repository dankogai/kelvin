// #818: math's complex numbers are cf64 and cf32, a complex of floats by
// the name, complexFloat64 and complexFloat32 by their long names. They
// were c64 and c32, complex64 and complex32: those name nothing of the
// prelude now, and are a program's own to give, with no hiding of math's
struct c64 { n: i64 }
typealias complex64 = c64
let c32(x:i64):i64 { x * 2 }
let complex32(x:i64):i64 { x + 32 }
let main():i32 {
    let z = cf64(1.5, -2.0)
    let w:complexFloat32 = cf32(z)
    let own = (c64){64}
    let other:complex64 = own
    println(z, " ", z.typename, " ", w, " ", w.typename)
    println(own, " ", own.typename, " ", other.n, " ", c32(16), " ", complex32(0))
    println(abs(complexFloat64(3.0, 4.0)), " ", (1.0.i).typename, " ", ((0.5:f32).i).typename, " ", sizeof(cf64), " ", sizeof(cf32))
    println(Kelvin.cf64(0.0, 1.0) * z, " ", exp(cf64(0.0, 0.0)), " ", z.conj(), " ", cf64("2.0.i"), " ", z.hex)
    return 0
}
// out: (1.5-2.0.i) cf64 (1.5-2.0.i) cf32
// out: {n: 64} c64 64 32 32
// out: 5.0 cf64 cf32 16 8
// out: (2.0+1.5.i) (1.0+0.0.i) (1.5+2.0.i) (0.0+2.0.i) (+0x1.8p0-0x1p+1.i)

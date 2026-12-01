// z ** w (#380) of <math>'s cf64 and cf32, pow's, with an f64 or an f32 on
// either side; x **= y. C99's _Complex is left out (#404): cf64 is Kelvin's
#import <math>
let main():int32 {
    let i = cf64(0.0, 1.0)
    let z = cf64(1.0, 1.0)
    println(i ** i, " ", 2.0 ** i, " ", z ** z)
    let h:cf32 = cf32(z)
    println(h ** h)
    var w = z
    w **= 2.0
    println(abs(w - cf64(0.0, 2.0)) < 1e-15, " ", abs(z ** 2 - cf64(0.0, 2.0)) < 1e-15)
    return 0
}
// out: (0.20787957635076193+0.0.i) (0.76923890136397211+0.63896127631363475.i) (0.27395725383012109+0.58370075875861471.i)
// out: (0.273957253+0.583700776.i)
// out: true true

// cf32 and cf64 do not mix: convert one (#43)
#import <math>
let main():int32 {
    let z:cf64 = cf64(1.0, 2.0)
    let h:cf32 = cf32(1.0:float32, 2.0:float32)
    let s:cf64 = z + h
    return 0
}
// error: no operator + takes cf64 and cf32

// a CBI and a ci64 do not mix: convert one, CBI(z) or ci64(z) (#820)
#import <BigNum>
let main():int32 {
    let z = CBI(1, 2) + ci64(1, 2)
    return 0
}
// error: no operator + takes CBI and ci64

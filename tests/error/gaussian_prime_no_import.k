// z.isGaussianPrime comes with #import <GaussianPrime>: with no import a ci64 has none (#831)
let main():int32 {
    println(ci64(3).isGaussianPrime)
    return 0
}
// error: ci64 has no member 'isGaussianPrime'

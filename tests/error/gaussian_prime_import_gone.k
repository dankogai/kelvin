// #import <GaussianPrime>: merged into <Prime>, the user's order, and an
// error that names it, as <BigFloat>'s of #590 (#883)
#import <GaussianPrime>
let main():int32 {
    println(ci64(3).isGaussianPrime)
    return 0
}
// error: <GaussianPrime> is <Prime> now, with z.isGaussianPrime of a ci64, a ci128 and a CBI (#883): write #import <Prime>

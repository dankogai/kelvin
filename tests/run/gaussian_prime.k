// z.isGaussianPrime (#831), with #import <GaussianPrime>: whether a
// Gaussian integer is a Gaussian prime, a bool, of a ci64, a ci128 and
// a CBI. One part 0 and the other's magnitude a prime that leaves 3 by
// 4; or neither 0 and the norm, a² + b², a prime
#import <GaussianPrime>
let main():i32 {
    // 1 + i, of norm 2; 3, 7 and 11, which leave 3 by 4; not 2, which is -i (1 + i)², nor 5, which is (2 + i)(2 - i)
    println((1 + 1.i).isGaussianPrime, " ", ci64(3).isGaussianPrime, " ", ci64(7).isGaussianPrime, " ", ci64(2).isGaussianPrime, " ", ci64(5).isGaussianPrime, " ", (2 + 1.i).isGaussianPrime, " ", (2 - 1.i).isGaussianPrime)
    // on the imaginary axis the same, and of either sign; a unit and 0 are none
    println(ci64(0, -7).isGaussianPrime, " ", ci64(0, 13).isGaussianPrime, " ", ci64(-3).isGaussianPrime, " ", ci64(1).isGaussianPrime, " ", ci64(0, 1).isGaussianPrime, " ", ci64(0).isGaussianPrime)
    // z times a unit and z's conjugate are primes with it; a product is none
    let z = ci64(2, 1)
    println(z.i.isGaussianPrime, " ", (-z).isGaussianPrime, " ", z.conj().isGaussianPrime, " ", (z * z).isGaussianPrime, " ", z.isGaussianPrime.typename)
    // the first of them, by their norms: every one of a norm below 30, of the first quadrant and the real axis
    var shown = 0
    for a in 0..<6 {
        for b in 0..<6 {
            if ci64(a, b).isGaussianPrime && a * a + b * b < 30 {
                print(shown > 0 ? " " : "", ci64(a, b))
                shown += 1
            }
        }
    }
    println(": ", shown)
    // to the ends of an i64: the greatest prime below 2^63 leaves 3 by 4
    println(ci64(9223372036854775783, 0).isGaussianPrime, " ", ci64(i64.max, 0).isGaussianPrime, " ", ci64(i64.min, i64.min).isGaussianPrime)
    // a ci128: 2^127 - 1 is a prime that leaves 3 by 4; a norm past 128 bits is BigInt's to tell
    println(ci128(1, 1).isGaussianPrime, " ", ci128(5).isGaussianPrime, " ", ci128(i128.max).isGaussianPrime, " ", ci128(i128.max, 2).isGaussianPrime, " ", ci128(i128.min, i128.min).isGaussianPrime)
    // a CBI, of any size: 2^521 - 1 leaves 3 by 4
    println((1n + 1n.i).isGaussianPrime, " ", CBI(5).isGaussianPrime, " ", CBI((1n << 521) - 1).isGaussianPrime, " ", CBI(0n, (1n << 127) - 1).isGaussianPrime, " ", CBI(1n << 89, 1n).isGaussianPrime)
    // <Prime> and <BigNum> come with it
    println(97.isPrime, " ", 7n.isPrime, " ", CBI(3, 4).norm(), " ", gcd(ci64(4, 7), ci64(1, -8)).isGaussianPrime)
    return 0
}
// out: true true true false false true true
// out: true false true false false false
// out: true true true false bool
// out: (0+3.i) (1+1.i) (1+2.i) (1+4.i) (2+1.i) (2+3.i) (2+5.i) (3+0.i) (3+2.i) (4+1.i) (5+2.i): 11
// out: true false false
// out: true false true false false
// out: true false true true false
// out: true true 25n true

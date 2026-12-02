// modules/GaussianPrime.k - whether a Gaussian integer is a Gaussian
// prime (#831): z.isGaussianPrime, a bool, of a ci64, a ci128 and a CBI.
//
//     #import <GaussianPrime>
//     println((1 + 1.i).isGaussianPrime, " ", ci64(3).isGaussianPrime, " ", ci64(5).isGaussianPrime)   // true true false
//     println((2 + 1.i).isGaussianPrime, " ", CBI(1n << 89, 1n).isGaussianPrime)
//
// a + b.i is a Gaussian prime where one of its parts is 0 and the
// other's magnitude is a prime that leaves 3 when divided by 4, as 3, 7
// and 11 do; or where neither is 0 and its norm, a² + b², is a prime, as
// 1 + i's 2 and 2 + i's 5 are. So 2 is none, being -i times (1 + i)
// squared, and 5 none, being (2 + i)(2 - i); a unit, 1, i, -1 and -i,
// is none, and 0 none.
//
// Whether a number is prime is <Prime>'s, which this imports: of a norm
// that fits 128 bits it is sure, and of a greater one, a ci128's past 63
// bits a part and a CBI's, it is BigInt's isPrime, which no composite is
// known to pass. <BigNum> comes with it, for CBI.
#import <Prime>
#import <BigNum>

// the magnitude of an i64 and of an i128, the least one's too
let gaussian_size(v:i64):u64 { v < 0 ? (0 as u64) - (v as u64) : v as u64 }
let gaussian_size(v:i128):u128 { v < 0 ? (0 as u128) - (v as u128) : v as u128 }

extend ci64 {
    let isGaussianPrime:bool {
        let a:u64 = gaussian_size(self.real)
        let b:u64 = gaussian_size(self.imag)
        if a == 0 { return (b & 3) == 3 && b.isPrime }
        if b == 0 { return (a & 3) == 3 && a.isPrime }
        let n:u128 = (a as u128) * (a as u128) + (b as u128) * (b as u128)   // 2^127 at most
        return n.isPrime
    }
}

extend ci128 {
    let isGaussianPrime:bool {
        let a:u128 = gaussian_size(self.real)
        let b:u128 = gaussian_size(self.imag)
        if a == 0 { return (b & 3) == 3 && b.isPrime }
        if b == 0 { return (a & 3) == 3 && a.isPrime }
        let most:u128 = (1 as u128) << 63
        if a <= most && b <= most {                      // its norm fits a u128
            let n:u128 = a * a + b * b
            return n.isPrime
        }
        let x = prime_big_of(a)
        let y = prime_big_of(b)
        let n = x * x + y * y
        return n.isPrime
    }
}

extend CBI {
    let isGaussianPrime:bool {
        let a = self.real.abs
        let b = self.imag.abs
        if a.isZero { return b % 4 == 3 && b.isPrime }
        if b.isZero { return a % 4 == 3 && a.isPrime }
        let n = a * a + b * b
        return n.isPrime
    }
}

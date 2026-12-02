"""tools/gaussian_prime_ref.py SEED N OUT: a Kelvin program that checks z.isGaussianPrime of a ci64, a ci128 and a CBI,
with #import <GaussianPrime>, against Python: a part 0 and the other's magnitude a prime that leaves 3 by 4, or a
norm that is prime; a prime by Miller and Rabin's test of the first 13 primes, sure below 3.3e24, and 40 more
bases past it"""
import sys, random
SMALL = [2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41]
def is_prime(n):
    if n < 2: return False
    for p in SMALL:
        if n % p == 0: return n == p
    d, s = n - 1, 0
    while d % 2 == 0: d //= 2; s += 1
    bases = SMALL + ([random.randrange(2, n - 1) for _ in range(40)] if n >= 3317044064679887385961981 else [])
    for a in bases:
        x = pow(a, d, n)
        if x in (1, n - 1): continue
        for _ in range(s - 1):
            x = x * x % n
            if x == n - 1: break
        else: return False
    return True
def gp(a, b):
    a, b = abs(a), abs(b)
    if a == 0: return b % 4 == 3 and is_prime(b)
    if b == 0: return a % 4 == 3 and is_prime(a)
    return is_prime(a * a + b * b)
def lit64(x): return 'i64.min' if x == -2 ** 63 else str(x)
def lit128(x): return 'i128.min' if x == -2 ** 127 else str(x) if -2 ** 31 < x < 2 ** 31 else 'i128("%d")' % x
def litbig(x): return '%dn' % x if x >= 0 else '-%dn' % -x
KIND = {'ci64': (lit64, 63), 'ci128': (lit128, 127), 'CBI': (litbig, 200)}
def sign(v): return v if random.random() < .5 else -v
def one(bits):                             # a pair that is a Gaussian prime half the time
    r = random.random()
    k = random.randint(2, bits)
    if r < .25:                            # on an axis: a prime that leaves 3 by 4, or one that leaves 1, or a composite
        p = random.getrandbits(k) | 1
        if random.random() < .7:
            while not is_prime(p): p += 2
        p = min(p, 2 ** bits - 1)
        return (sign(p), 0) if random.random() < .5 else (0, sign(p))
    k = random.randint(2, bits - 1) if bits <= 127 else k
    a, b = random.getrandbits(k) + 1, random.getrandbits(random.randint(1, k)) + 1
    if r < .65:                            # a norm that is prime
        for _ in range(4000):
            if is_prime(a * a + b * b): break
            b += 1
    lim = 2 ** bits - 1
    a, b = min(a, lim), min(b, lim)
    return (sign(a), sign(b)) if random.random() < .5 else (sign(b), sign(a))
seed, n, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
random.seed(seed)
L = []; k = 0
def same(expr, want, what):
    global k
    L.append('    same(%s.isGaussianPrime, %s, "%s", &bad)' % (expr, 'true' if want else 'false', what)); k += 1
# every Gaussian integer of parts from -12 to 12, counted
grid = sum(1 for a in range(-12, 13) for b in range(-12, 13) if gp(a, b))
for i in range(n):
    for name, (lit, bits) in KIND.items():
        a, b = one(bits)
        same('%s(%s, %s)' % (name, lit(a), lit(b)), gp(a, b), '%s %d' % (name, i))
# the ends
for name, (lit, bits) in list(KIND.items())[:2]:
    lo, hi = -2 ** bits, 2 ** bits - 1
    for a, b in ((hi, 0), (lo, 0), (lo, lo), (hi, hi), (0, hi), (hi, 2), (hi, 1), (lo, 1)):
        same('%s(%s, %s)' % (name, lit(a), lit(b)), gp(a, b), '%s end' % name)
H = ['''// z.isGaussianPrime of a ci64, a ci128 and a CBI, with #import <GaussianPrime> (#831), %d of them and the %d
// Gaussian primes of parts from -12 to 12, against Python: a part 0 and the other's magnitude a prime that leaves 3
// by 4, or a norm that is prime. Written by tools/gaussian_prime_ref.py %d %d
// out: %d of 625
// out: 0 bad of %d
#import <GaussianPrime>
let same(got:bool, want:bool, what:cstr, n:i64^) {
    if got != want { println("BAD ", what, " ", got, " want ", want); n^ += 1 }
}
let main():i32 {
    var bad:i64 = 0
    var count:i64 = 0
    for a in -12..<13 {
        for b in -12..<13 {
            if ci64(a, b).isGaussianPrime { count += 1 }
            if ci64(a, b).isGaussianPrime != ci128(a, b).isGaussianPrime || ci64(a, b).isGaussianPrime != CBI(a, b).isGaussianPrime { bad += 1 }
        }
    }
    println(count, " of 625")''' % (k, grid, seed, n, grid, k)]
open(out, 'w').write('\n'.join(H + L + ['    println(bad, " bad of %d")' % k, '    return 0', '}']) + '\n')

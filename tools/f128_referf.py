"""tools/f128_referf.py SEED N OUT: a Kelvin program, with no import, that checks an f128's erf and erfc (#840) against
mpmath at 1400 bits, each the nearest f128: of tiny and subnormal numbers, about 1, by 2.5 where the two ways meet, far
out, where erfc is a subnormal, and below 0. It needs mpmath"""
import sys, os, random
from fractions import Fraction
import mpmath
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
mpmath.mp.prec = 1400
def rf(blo, bhi, neg=None):
    f = random.getrandbits(112) if random.random() < .7 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, random.getrandbits(30)])
    v = Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return pack(random.random() < .5 if neg is None else neg, v)
def sub():
    hi, lo = random.getrandbits(48) >> random.randint(0, 47), random.getrandbits(64)
    return ((random.getrandbits(1) << 63) | hi, lo or 1)
def of(v): return (0, 0) if v == 0 else pack(v < 0, abs(Fraction(v)))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def mp(a):
    v = value(*a); return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def bits_of(m):
    if m == 0: return 0, 0
    return pack(m < 0, Fraction(int(m.man)) * Fraction(2) ** int(m.exp))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
body = []
count = 0
def same(expr, r, what):
    global count
    body.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
def both(a, k):
    same('erf(%s)' % lit(a), bits_of(mpmath.erf(mp(a))), 'erf %s' % k)
    same('erfc(%s)' % lit(a), bits_of(mpmath.erfc(mp(a))), 'erfc %s' % k)
for k in range(N):
    both(rf(-120, 1), k)
    both(rf(-16382, -121) if k % 3 else sub(), 'tiny %d' % k)
    both(of(Fraction(random.randint(-2 ** 40, 2 ** 40), 2 ** 40) * 3), 'by 1 %d' % k)
    both(of(Fraction(5, 2) + Fraction(random.randint(-2 ** 30, 2 ** 30), 2 ** 33)), 'by 2.5 %d' % k)
    both(of(Fraction(random.randint(25 * 2 ** 20, 107 * 2 ** 20), 2 ** 20) * random.choice([1, -1])), 'far %d' % k)
    both(of(Fraction(random.randint(int(106.0 * 2 ** 30), int(107.0 * 2 ** 30)), 2 ** 30)), 'by the least %d' % k)
    both(rf(7, 9), 'past %d' % k)
L = ['''// An f128's erf and erfc (#840), with no import: %d results against mpmath at 1400 bits, each the nearest f128.
// Written by tools/f128_referf.py %s %s
// out: 0 bad of %d''' % (count, sys.argv[1], sys.argv[2], count),
     'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }']
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

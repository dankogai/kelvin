"""tools/f128_refgamma.py SEED N OUT [zeros]: a Kelvin program, with no import, that checks an f128's lgamma and tgamma
(#841) against mpmath at 2400 bits, each the nearest f128: of tiny numbers, by 1 and by 2 where lgamma is 0, by 64
where Stirling's series begins, far out, by the greatest tgamma and the least, below 0 by the whole numbers, and below 0
away from the zeros of lgamma. With zeros, SEED and N aside, lgamma of the seven f128s nearest each of its zeros below
-2, from -2 to -41, where the two parts of the reflection all but cancel and the working number keeps some 21 bits
past the result's last: there it is the nearest but within 2^-21 of the middle of two, as floatingpoint.md says. It
needs mpmath"""
import sys, os, random
from fractions import Fraction
import mpmath
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
mpmath.mp.prec = 2400
def rf(blo, bhi, neg=None):
    f = random.getrandbits(112) if random.random() < .7 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, random.getrandbits(30)])
    v = Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return pack(random.random() < .5 if neg is None else neg, v)
def of(v): return (0, 0) if v == 0 else pack(v < 0, abs(Fraction(v)))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def mp(a):
    v = value(*a); return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def bits_of(m):
    if mpmath.isinf(m): return ((1 << 63) if m < 0 else 0) | (0x7fff << 48), 0
    if m == 0: return 0, 0
    return pack(m < 0, Fraction(int(m.man)) * Fraction(2) ** int(m.exp))
def lg(v): return mpmath.re(mpmath.loggamma(v)) if v > 0 else mpmath.log(abs(mpmath.gamma(v)))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
ZEROS = len(sys.argv) > 4 and sys.argv[4] == 'zeros'
body = []
count = 0
def same(expr, r, what):
    global count
    body.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
def both(a, k, g=True):
    v = mp(a)
    same('lgamma(%s)' % lit(a), bits_of(lg(v)), 'lgamma %s' % k)
    if g: same('tgamma(%s)' % lit(a), bits_of(mpmath.gamma(v)), 'tgamma %s' % k)
def near_zero(a):                        # within 2^-8 of lgamma's 0 below -2
    v = mp(a)
    return v < -2 and abs(lg(v)) < mpmath.mpf(2) ** -8
def step(b, d):                          # the f128 d steps from b, toward greater magnitudes
    raw = (b[0] << 64) | b[1]; raw += d; return raw >> 64, raw & (2 ** 64 - 1)
for n in (range(2, 41) if ZEROS else []):
    a, b = mpmath.mpf(-n - 1), mpmath.mpf(-n)
    m = mpmath.findroot(mpmath.digamma, a + mpmath.mpf('0.5'))        # where |gamma| is least
    if abs(mpmath.gamma(m)) >= 1: continue
    for side in (0, 1):
        lo, hi = (a, m) if side == 0 else (m, b)
        for _ in range(500):
            mid = (lo + hi) / 2
            if (lg(mid) > 0) == (side == 0): lo = mid
            else: hi = mid
        c = bits_of((lo + hi) / 2)
        for d in range(-3, 4):
            q = step(c, d)
            if value(*q).denominator == 1: continue
            same('lgamma(%s)' % lit(q), bits_of(lg(mp(q))), 'zero %d.%d %+d' % (n, side, d))
for k in range(0 if ZEROS else N):
    both(rf(-130, -1, False), 'small %d' % k)
    both(rf(-16382, -131, False), 'tiny %d' % k)
    for c in (1, 2):
        t = Fraction(random.getrandbits(random.randint(1, 100)) + 1, 2 ** random.randint(105, 113)) * random.choice([1, -1])
        both(of(c + t), 'by %d %d' % (c, k))
        both(of(c + Fraction(random.randint(-2 ** 20, 2 ** 20), 2 ** 25)), 'about %d %d' % (c, k))
    both(of(64 + Fraction(random.randint(-2 ** 30, 2 ** 30), 2 ** 32)), 'by 64 %d' % k)
    both(rf(2, 10, False), 'up %d' % k)
    a = rf(11, 16383, False); both(a, 'far %d' % k, mp(a) < 1800)
    both(of(Fraction(random.randint(1750 * 2 ** 20, 1756 * 2 ** 20), 2 ** 20)), 'by the greatest %d' % k)
    n = random.randint(1, 60)
    a = of(-n + Fraction(random.choice([1, -1]) * (random.getrandbits(random.randint(1, 60)) + 1), 2 ** random.randint(60, 105)))
    if not near_zero(a): both(a, 'by -%d %d' % (n, k))
    a = rf(-6, 10, True)
    if mp(a) != int(mp(a)) and not near_zero(a): both(a, 'below 0 %d' % k)
    a = of(-Fraction(random.randint(1700 * 2 ** 20, 1800 * 2 ** 20), 2 ** 20))
    if mp(a) != int(mp(a)): both(a, 'by the least %d' % k)
L = ['''// An f128's lgamma and tgamma (#841), with no import: %d results against mpmath at 2400 bits, each the nearest
// f128%s. Written by tools/f128_refgamma.py %s
// out: 0 bad of %d''' % (count, ', lgamma of the f128s nearest its zeros below -2' if ZEROS else '', ' '.join(sys.argv[1:3] + sys.argv[4:]), count),
     'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }']
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

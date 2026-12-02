"""tools/f128_refkernel.py SEED N OUT [GROUP]: a Kelvin program, with no import, that checks an f128's functions of
the working number (#835, #836) against mpmath at 1400 bits, each result the nearest f128, a tie to the even one.
GROUP a, the default: exp, expm1, log, log1p, log2, log10, cbrt, sinh, cosh, tanh, asinh, acosh, atanh, pow, **
and hypot; b: sin, cos, tan, asin, acos, atan and atan2. With the random ones, what lies nearest the middle of two
f128s: exp of k * 2^-56, log of 1 less k * 2^-113, and their kin. It needs mpmath"""
import sys, os, random
from fractions import Fraction
import mpmath
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
mpmath.mp.prec = 1400
def rf(blo, bhi, neg=None):              # an f128 of any 113 bits, its top bit's power of 2 from blo to bhi
    f = random.getrandbits(112) if random.random() < .7 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, random.getrandbits(30)])
    v = Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return pack(random.random() < .5 if neg is None else neg, v)
def sub():                               # a subnormal
    hi, lo = random.getrandbits(48) >> random.randint(0, 47), random.getrandbits(64)
    return ((random.getrandbits(1) << 63) | hi, lo or 1)
def of(v): return pack(v < 0, abs(Fraction(v)))          # the f128 of an exact Fraction
def mp(a):
    v = value(*a); return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def bits_of(m):                          # the nearest f128 to an mpf
    if mpmath.isinf(m): return ((1 << 63) if m < 0 else 0) | (0x7fff << 48), 0
    if m == 0: return 0, 0
    f = Fraction(int(m.man)) * Fraction(2) ** int(m.exp)
    return pack(m < 0, f)
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
random.seed(int(sys.argv[1])); N = int(sys.argv[2]); G = sys.argv[4] if len(sys.argv) > 4 else 'a'
L = ['let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }']
body = []
count = 0
def same(expr, r, what):
    global count
    body.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
def one(f, a, k, fn=None):
    same('%s(%s)' % (f, lit(a)), bits_of((fn or getattr(mpmath, f))(mp(a))), '%s %s' % (f, k))
log2 = lambda v: mpmath.log(v) / mpmath.log(2)
cbrt = lambda v: mpmath.sign(v) * mpmath.cbrt(abs(v))
if G == 'a':
    for k in range(N):
        one('exp', rf(-120, 13), k); one('expm1', rf(-120, 13), k)
        a = rf(-16382, 16383, False) if k % 4 else sub(); a = (a[0] & (2 ** 63 - 1), a[1])
        one('log', a, k); one('log2', a, k, log2); one('log10', a, k); one('cbrt', rf(-16382, 16383) if k % 4 else sub(), k, cbrt)
        one('log', of(1 + Fraction(random.getrandbits(random.randint(1, 60)) + 1, 2 ** 112)), '%d above 1' % k)
        one('log', of(1 - Fraction(random.getrandbits(random.randint(1, 60)) + 1, 2 ** 113)), '%d below 1' % k)
        a = rf(-120, 100)
        if mp(a) <= -1: a = (a[0] & (2 ** 63 - 1), a[1])
        one('log1p', a, k)
        a = rf(-120, 13); one('sinh', a, k); one('cosh', a, k); one('tanh', rf(-120, 8), k)
        one('asinh', rf(-16382, 16383) if k % 3 else rf(-120, 3), k)
        one('acosh', of(1 + Fraction(random.getrandbits(random.randint(1, 112)) + 1, 2 ** 112)) if k % 2 else rf(0, 16383, False), k)
        one('atanh', rf(-120, -1) if k % 2 else of((1 - Fraction(random.getrandbits(random.randint(1, 100)) + 1, 2 ** 113)) * random.choice([1, -1])), k)
        a = rf(-60, 60, False); b = rf(-8, 6)
        same('pow(%s, %s)' % (lit(a), lit(b)), bits_of(mpmath.power(mp(a), mp(b))), 'pow %d' % k)
        a = rf(-16382, 16383, False); b = rf(-20, 3)
        same('%s ** %s' % (lit(a), lit(b)), bits_of(mpmath.power(mp(a), mp(b))), '** far %d' % k)
        a = rf(-3, 3, True); n = random.randint(65, 4000) * random.choice([1, -1])
        same('pow(%s, f128(%d))' % (lit(a), n), bits_of(mpmath.power(mp(a), n)), 'pow whole %d' % k)
        w = rf(-100, 100); n = random.randint(-64, 64) or 3
        same('%s ** %d' % (lit(w), n) if n >= 0 else '%s ** (%d)' % (lit(w), n), of(value(*w) ** n), '** whole %d' % k)
        e = random.choice([-16000, -100, 0, 100, 8000]); a = rf(e, e + random.randint(0, 3)); b = rf(e - random.choice([0, 1, 5, 60, 119]), e)
        same('hypot(%s, %s)' % (lit(a), lit(b)), bits_of(mpmath.sqrt(mp(a) ** 2 + mp(b) ** 2)), 'hypot %d' % k)
    for k in range(1, 41):               # by the middle of two f128s
        for s in (1, -1):
            one('exp', of(Fraction(s * k, 2 ** 56)), 'of %d * 2^-56' % (s * k))
            one('expm1', of(Fraction(s * k, 2 ** 112)), 'of %d * 2^-112' % (s * k))
            one('log1p', of(Fraction(s * k, 2 ** 112)), 'of %d * 2^-112' % (s * k))
        one('cosh', of(Fraction(k, 2 ** 56)), 'of %d * 2^-56' % k)
        one('log', of(1 - Fraction(k, 2 ** 113)), 'of 1 less %d * 2^-113' % k)
        one('log', of(1 + Fraction(k, 2 ** 112)), 'of 1 and %d * 2^-112' % k)
        one('acosh', of(1 + Fraction(k, 2 ** 112)), 'of 1 and %d * 2^-112' % k)
    for t in ('11356.5', '11356.6', '-11355.2', '-11400', '-11432.7', '-11433.5'):       # by the greatest and the least
        a = of(Fraction(t)); one('exp', a, 'of ' + t)
        if t[0] != '-': one('sinh', a, 'of ' + t); one('cosh', of(Fraction(t) + Fraction(7, 10)), 'of %s and 0.7' % t)
    for n in (2, 3, 7, 10, 12345, 2 ** 37 - 1):
        same('cbrt(%s)' % lit(of(Fraction(n ** 3))), of(Fraction(n)), 'cbrt of %d cubed' % n)
    for e in (-16494, -1000, -1, 1, 77, 16383):
        same('log2(%s)' % lit(of(Fraction(2) ** e)), of(Fraction(e)), 'log2 of 2 to %d' % e)
    for e in (1, 2, 5, 22, 34, 48):
        same('log10(%s)' % lit(of(Fraction(10) ** e)), of(Fraction(e)), 'log10 of 10 to %d' % e)
else:
    for k in range(N):
        for a in (rf(-120, 20), rf(-3, 16383), of(Fraction(random.randint(1, 10 ** random.randint(1, 30))) * Fraction(884279719003555, 281474976710656) / 2)):
            one('sin', a, k); one('cos', a, k); one('tan', a, k)
        a = rf(-120, -1); one('asin', a, k); one('acos', a, k)
        a = of((1 - Fraction(random.getrandbits(random.randint(1, 100)) + 1, 2 ** 113)) * random.choice([1, -1])); one('asin', a, 'by 1 %d' % k); one('acos', a, 'by 1 %d' % k)
        one('atan', rf(-120, 120), k); one('atan', rf(-16382, 16383) if k % 4 else sub(), 'far %d' % k)
        a = rf(-50, 50); b = rf(-50, 50)
        same('atan2(%s, %s)' % (lit(a), lit(b)), bits_of(mpmath.atan2(mp(a), mp(b))), 'atan2 %d' % k)
        a = rf(-16382, 16383); b = rf(-16382, 16383)
        same('atan2(%s, %s)' % (lit(a), lit(b)), bits_of(mpmath.atan2(mp(a), mp(b))), 'atan2 far %d' % k)
    for k in range(1, 400):              # the f128s nearest the quarter turns, where a sine or a cosine is all but 0
        a = bits_of(mpmath.pi * k / 2); one('sin', a, 'by %d quarter turns' % k); one('cos', a, 'by %d quarter turns' % k); one('tan', a, 'by %d quarter turns' % k)
    for e in (200, 1000, 5000, 16000, 16383):
        a = bits_of(mpmath.floor(mpmath.mpf(2) ** e / mpmath.pi) * mpmath.pi); one('sin', a, 'by a turn near 2^%d' % e); one('cos', a, 'by a turn near 2^%d' % e)
L += ['let main():i32 {', '    var bad:i64 = 0']
# a function of a thousand statements is slow to compile: parts of 200
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
L = L[:1]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}', '// out: 0 bad of %d' % count]
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

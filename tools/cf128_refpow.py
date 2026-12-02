"""tools/cf128_refpow.py SEED N OUT: a Kelvin program, with no import, that checks a cf128's pow (#842) against mpmath
at 3000 bits, each part the nearest f128: z and w of all sizes, a whole w, a real w, z on an axis and on a diagonal,
z by the unit circle, and z ** x and x ** w of an f128. It needs mpmath"""
import sys, os, random
from fractions import Fraction
import mpmath
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
mpmath.mp.prec = 3000
def rf(blo, bhi):
    v = Fraction((1 << 112) | random.getrandbits(112), 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return v if random.random() < .5 else -v
def bits(v): return (0, 0) if v == 0 else pack(v < 0, abs(v))
def exact(v): return value(*bits(v))
def lit(v): b = bits(v); return '(f128){0x%x, 0x%x}' % (b[1], b[0])
def z(c): return 'cf128(%s, %s)' % (lit(c[0]), lit(c[1]))
def mp(v): return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def frac(m):                             # an mpf's Fraction, exactly; past any f128 an infinity's stand-in, and far below 0
    if m == 0: return Fraction(0)
    if abs(m) > mpmath.mpf(2) ** 16400: return Fraction(2) ** 16400 * (1 if m > 0 else -1)
    if abs(m) < mpmath.mpf(2) ** -16600: return Fraction(0)
    sign, man, exp, bc = m._mpf_
    v = Fraction(int(man)) * Fraction(2) ** int(exp)
    return -v if sign else v
def power(c, d):                         # mpmath's principal power, a zero part exactly 0 where it is
    a, b = mp(c[0]), mp(c[1]); x, y = mp(d[0]), mp(d[1])
    w = mpmath.power(mpmath.mpc(a, b), mpmath.mpc(x, y))
    t = mpmath.mpf(2) ** -2900 * abs(w)
    return mpmath.mpc(0 if abs(w.real) < t else w.real, 0 if abs(w.imag) < t else w.imag)
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
body = []
count = 0
def same(expr, w, what):
    global count
    r, i = bits(frac(w.real)), bits(frac(w.imag))
    body.append('    same(%s, 0x%x, 0x%x, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], i[0], i[1], what)); count += 1
def case(k):
    zero = Fraction(0)
    if k == 0: return (rf(-3, 3), rf(-3, 3)), (rf(-3, 2), rf(-3, 2))
    if k == 1: return (rf(-60, 60), rf(-60, 60)), (rf(-6, 3), rf(-6, 3))
    if k == 2: return (rf(-3, 3), rf(-3, 3)), (Fraction(random.randint(-64, 64)), zero)
    if k == 3: return (rf(-10, 10), rf(-10, 10)), (rf(-4, 4), zero)
    if k == 4:
        t = rf(-20, 20); s = random.choice([1, -1])
        return random.choice([(t, zero), (zero, t), (t, s * t)]), (rf(-5, 5), zero) if random.random() < .7 else (rf(-3, 3), rf(-3, 3))
    if k == 5:
        a = abs(rf(-3, -1)); t = mpmath.sqrt(1 - mp(a) ** 2)
        b = frac(mpmath.mpf(int(t * mpmath.mpf(2) ** 113)) / mpmath.mpf(2) ** 113)
        return (a, b), (rf(-3, 6), rf(-3, 3))
    if k == 6:                                   # by the unit circle, to a great real w: an angle of up to 2^120
        a = abs(rf(-3, -1)); t = mpmath.sqrt(1 - mp(a) ** 2)
        b = frac(mpmath.mpf(int(t * mpmath.mpf(2) ** 113)) / mpmath.mpf(2) ** 113)
        return (a, b), (rf(10, 120), zero)
    return (rf(-200, 200), rf(-200, 200)), (rf(-8, 0), rf(-8, 0))
for n in range(N):
    for k in range(8):
        c, d = case(k)
        c = tuple(exact(v) for v in c); d = tuple(exact(v) for v in d)
        same('pow(%s, %s)' % (z(c), z(d)), power(c, d), 'pow %d.%d' % (n, k))
    c = tuple(exact(v) for v in (rf(-3, 3), rf(-3, 3))); x = exact(rf(-3, 3))
    same('pow(%s, %s)' % (z(c), lit(x)), power(c, (x, Fraction(0))), 'pow f128 %d' % n)
    x = exact(abs(rf(-3, 3)))
    same('%s ** %s' % (lit(x), z(c)), power((x, Fraction(0)), c), '** %d' % n)
L = ['''// A cf128's pow (#842), with no import: %d results against mpmath at 3000 bits, each part the nearest f128.
// Written by tools/cf128_refpow.py %s %s
// out: 0 bad of %d''' % (count, sys.argv[1], sys.argv[2], count),
     'let same(x:cf128, rh:u64, rl:u64, ih:u64, il:u64, what:cstr, n:i64^) {',
     '    if x.real.hi != rh || x.real.lo != rl || x.imag.hi != ih || x.imag.lo != il { println("BAD ", what, " ", x.hex); n^ += 1 }',
     '}']
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

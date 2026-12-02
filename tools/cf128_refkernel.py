"""tools/cf128_refkernel.py SEED N OUT [far]: a Kelvin program, with no import, that checks a cf128's functions of the
working number (#837), exp, log, sqrt, the sines and their inverses, against mpmath at 3000 bits: each part the
nearest f128 to the function's. With the plain ones, what takes the bits of a lesser way: a z by 1 and by i, where
asin, acos, atan and atanh branch, by the unit circle, where a logarithm's real part is all but 0, on the axes,
and of parts far apart. With far (#845), the functions that have a value there, log, sqrt and the inverse ones, of
parts from 2^-16490 to 2^16000, of parts 200 bits apart there and of two subnormals, at 40000 bits. It needs
mpmath"""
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
def lit(v): b = bits(v); return '(f128){0x%x, 0x%x}' % (b[1], b[0])
def z(c): return 'cf128(%s, %s)' % (lit(c[0]), lit(c[1]))
def mp(v): return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def mpc(c): return mpmath.mpc(mp(c[0]), mp(c[1]))
def frac(m):                             # an mpf's Fraction, exactly
    sign, man, exp, bc = m._mpf_
    v = Fraction(int(man)) * Fraction(2) ** int(exp)
    return -v if sign else v
F = {'exp': mpmath.exp, 'log': mpmath.log, 'sqrt': mpmath.sqrt, 'sin': mpmath.sin, 'cos': mpmath.cos, 'tan': mpmath.tan,
     'asin': mpmath.asin, 'acos': mpmath.acos, 'atan': mpmath.atan, 'sinh': mpmath.sinh, 'cosh': mpmath.cosh,
     'tanh': mpmath.tanh, 'asinh': mpmath.asinh, 'acosh': mpmath.acosh, 'atanh': mpmath.atanh}
WAVES = ('exp', 'sinh', 'cosh', 'tanh', 'sin', 'cos', 'tan')
def case(k):                             # a z of the kind k
    one = Fraction(1)
    if k == 0: return rf(-4, 3), rf(-4, 3)
    if k == 1: return rf(-60, 6), rf(-60, 6)
    if k == 2: return rf(-200, 8), rf(-200, 8)
    if k == 3: return random.choice([1, -1]) * (one + rf(-100, -3)), rf(-100, -3)       # by 1
    if k == 4: return rf(-100, -3), random.choice([1, -1]) * (one + rf(-100, -3))       # by i
    if k == 5:                                                                           # by the unit circle
        a = abs(rf(-3, -1)); t = mpmath.sqrt(1 - mp(a) ** 2)
        b = frac(mpmath.mpf(int(t * mpmath.mpf(2) ** 113)) / mpmath.mpf(2) ** 113) + Fraction(random.randint(-3, 3), 2 ** 113)
        return random.choice([(a, b), (b, -a), (-a, b)])
    if k == 6: return rf(-3, 3), Fraction(0)                                             # the axes
    return Fraction(0), rf(-3, 3)
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
FAR = len(sys.argv) > 4 and sys.argv[4] == 'far'
if FAR:                                  # what has a value of parts of any size, and those parts (#845)
    mpmath.mp.prec = 40000
    F = {k: v for k, v in F.items() if k in ('log', 'sqrt', 'asin', 'acos', 'atan', 'asinh', 'acosh', 'atanh')}
    near = case
    def case(k):
        if k == 0: return rf(-16000, 16000), rf(-16000, 16000)
        if k == 1:
            e = random.randint(-16000, 16000); return rf(e, e + 3), rf(e - 200, e)
        if k == 2: return rf(-16490, -16300), rf(-16490, -16300)
        return near(k)
body = []
count = 0
def same(expr, w, what):
    global count
    r, i = bits(frac(w.real)), bits(frac(w.imag))
    body.append('    same(%s, 0x%x, 0x%x, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], i[0], i[1], what)); count += 1
for n in range(N):
    for k in range(8):
        for f in F:
            c = tuple(value(*bits(v)) for v in case(k))       # each part an f128, exactly
            if f in WAVES and (abs(c[0]) > 3000 or abs(c[1]) > 3000): c = (c[0] / 2 ** 4, c[1] / 2 ** 4)
            w = F[f](mpc(c))
            if k >= 6 and (w.real == 0 or w.imag == 0 or f in ('asin', 'acos', 'acosh', 'atanh', 'atan', 'asinh', 'log', 'sqrt')) and (c[0] == 0 or c[1] == 0):
                # on a cut the side is the zero's sign's: mpmath has none, so it is asked a hair off the axis, on the plus side
                e = Fraction(1, 2 ** 2000); w = F[f](mpc((c[0] if c[0] else e, c[1] if c[1] else e)))
                w = mpmath.mpc(w.real if abs(w.real) > mpmath.mpf(2) ** -1500 else 0, w.imag if abs(w.imag) > mpmath.mpf(2) ** -1500 else 0)
            same('%s(%s)' % (f, z(c)), w, '%s %d.%d' % (f, n, k))
L = ['''// cf128's functions with no import (#837): exp, log, sqrt, the sines and their inverses of the working number, %d
// results against mpmath at %d bits, each part the nearest f128 to the function's%s. Written by
// tools/cf128_refkernel.py %s
// out: 0 bad of %d''' % (count, mpmath.mp.prec, ', of parts of any size (#845)' if FAR else '', ' '.join(sys.argv[1:3] + sys.argv[4:]), count),
     'let same(x:cf128, rh:u64, rl:u64, ih:u64, il:u64, what:cstr, n:i64^) {',
     '    if x.real.hi != rh || x.real.lo != rl || x.imag.hi != ih || x.imag.lo != il { println("BAD ", what, " ", x.hex); n^ += 1 }',
     '}']
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

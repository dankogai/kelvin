"""tools/f128_refmath.py SEED N OUT: a Kelvin program, with no import, that checks an f128's exp2, fma, fmod, fmin,
fmax, copysign, floor, ceil, round, trunc, fabs and abs (#839): exp2 against mpmath at 1400 bits, the nearest f128, and
the others against exact Fractions. fma's are of what lies near the middle of two f128s, and of addends far apart.
It needs mpmath"""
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
def neg(a): return (a[0] ^ (1 << 63), a[1])
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def mp(a):
    v = value(*a); return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def bits_of(m):
    if mpmath.isinf(m): return ((1 << 63) if m < 0 else 0) | (0x7fff << 48), 0
    if m == 0: return 0, 0
    return pack(m < 0, Fraction(int(m.man)) * Fraction(2) ** int(m.exp))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
body = []
count = 0
def same(expr, r, what):
    global count
    body.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
def fmod(a, b):
    x, y = value(*a), value(*b); q = abs(x) / abs(y); r = abs(x) - (q.numerator // q.denominator) * abs(y)
    return ((a[0] >> 63) << 63, 0) if r == 0 else pack(bool(a[0] >> 63), r)
def whole(a, how):                       # floor 1, ceil 2, trunc 0, round 3 (a half away from zero)
    v = value(*a); n = v.numerator // v.denominator          # floor
    if how == 2 and n != v: n += 1
    if how == 0 and v < 0 and n != v: n += 1
    if how == 3:
        t = abs(v); m = t.numerator // t.denominator
        if t - m >= Fraction(1, 2): m += 1
        n = m if v >= 0 else -m
    return (a[0] & (1 << 63), 0) if n == 0 else of(Fraction(n))
for k in range(N):
    a = rf(-120, 13)
    same('exp2(%s)' % lit(a), bits_of(mpmath.power(2, mp(a))), 'exp2 %d' % k)
    a = of(Fraction(random.randint(-16600, 16500)) + random.choice([0, Fraction(1, 2), Fraction(-1, 4), Fraction(random.getrandbits(40), 2 ** 41)]))
    same('exp2(%s)' % lit(a), bits_of(mpmath.power(2, mp(a))), 'exp2 far %d' % k)
    e = random.randint(-200, 200)
    x, y = rf(e - 60, e + 60), rf(-60, 60)
    p = value(*x) * value(*y)
    for z in (of(-p + value(*rf(-300, 0)) * p) if p else rf(-10, 10), rf(e - 500, e + 500), of(-p) if abs(p) < Fraction(2) ** 16000 and abs(p) > Fraction(2) ** -16000 else rf(-10, 10), rf(-16000, 16000)):
        r = p + value(*z)
        same('fma(%s, %s, %s)' % (lit(x), lit(y), lit(z)), (0, 0) if r == 0 else of(r), 'fma %d' % k)
    m = of(Fraction(random.getrandbits(113) | 1) / 2 ** 113 + 1)                         # a product by the middle of two f128s
    t = of(1 + Fraction(1, 2 ** 113) * random.choice([1, -1]))
    z = of(Fraction(random.choice([1, -1]), 2 ** random.randint(114, 900)))
    same('fma(%s, %s, %s)' % (lit(m), lit(t), lit(z)), of(value(*m) * value(*t) + value(*z)), 'fma by a middle %d' % k)
    a, b = rf(-100, 100), rf(-100, 100)
    same('fmod(%s, %s)' % (lit(a), lit(b)), fmod(a, b), 'fmod %d' % k)
    for f in ('fmin', 'fmax'):
        va, vb = value(*a), value(*b)
        same('%s(%s, %s)' % (f, lit(a), lit(b)), a if (va < vb) == (f == 'fmin') else b, '%s %d' % (f, k))
    same('copysign(%s, %s)' % (lit(a), lit(b)), ((a[0] & ~(1 << 63)) | (b[0] & (1 << 63)), a[1]), 'copysign %d' % k)
    c = rf(-3, 120) if k % 3 else of(Fraction(random.randint(-99, 99), 2))
    for f, how in (('trunc', 0), ('floor', 1), ('ceil', 2), ('round', 3)):
        same('%s(%s)' % (f, lit(c)), whole(c, how), '%s %d' % (f, k))
    same('fabs(%s)' % lit(c), (c[0] & ~(1 << 63), c[1]), 'fabs %d' % k)
    same('abs(%s)' % lit(c), (c[0] & ~(1 << 63), c[1]), 'abs %d' % k)
L = ['''// An f128's exp2, fma, fmod, fmin, fmax, copysign, floor, ceil, round, trunc, fabs and abs (#839), with no import:
// %d results, exp2 against mpmath at 1400 bits, the others against exact Fractions. Written by tools/f128_refmath.py %s %s
// out: 0 bad of %d''' % (count, sys.argv[1], sys.argv[2], count),
     'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }']
parts = [body[i:i + 200] for i in range(0, len(body), 200)]
for i, p in enumerate(parts):
    L += ['let part%d(n:i64^) {' % i, '    var bad:i64 = 0'] + p + ['    n^ += bad', '}']
L += ['let main():i32 {', '    var bad:i64 = 0'] + ['    part%d(&bad)' % i for i in range(len(parts))]
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

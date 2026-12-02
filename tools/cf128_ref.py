"""tools/cf128_ref.py SEED N OUT: a Kelvin program that checks cf128's + - * / and abs against exact Fractions: each
operator the f128 operations it is made of, each rounded to the nearest f128 as tools/f128_ref.py's pack rounds, the
quotient by Smith's algorithm as modules/f128.k writes it; abs the nearest f128 to the square root of the norm"""
import sys, os, random, math
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
def fl(v):                               # the nearest f128 to a Fraction, as a Fraction; 0 of 0
    return Fraction(0) if v == 0 else value(*pack(v < 0, abs(v)))
def bits(v):
    return (0, 0) if v == 0 else pack(v < 0, abs(v))
def rnd(blo, bhi):
    f = random.getrandbits(112) if random.random() < .8 else random.choice([0, 1, (1 << 112) - 1, random.getrandbits(20)])
    v = Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return v if random.random() < .5 else -v
def lit(v): b = bits(v); return '(f128){0x%x, 0x%x}' % (b[1], b[0])
def z(c): return 'cf128(%s, %s)' % (lit(c[0]), lit(c[1]))
def add(a, b): return (fl(a[0] + b[0]), fl(a[1] + b[1]))
def sub(a, b): return (fl(a[0] - b[0]), fl(a[1] - b[1]))
def mul(a, b): return (fl(fl(a[0] * b[0]) - fl(a[1] * b[1])), fl(fl(a[0] * b[1]) + fl(a[1] * b[0])))
def div(a, b):                           # Smith's, as cf128_quotient
    if abs(b[0]) >= abs(b[1]):
        r = fl(b[1] / b[0]); d = fl(b[0] + fl(b[1] * r))
        return (fl(fl(a[0] + fl(a[1] * r)) / d), fl(fl(a[1] - fl(a[0] * r)) / d))
    r = fl(b[0] / b[1]); d = fl(b[1] + fl(b[0] * r))
    return (fl(fl(fl(a[0] * r) + a[1]) / d), fl(fl(fl(a[1] * r) - a[0]) / d))
def root(v):                             # the nearest f128 to the square root of a Fraction above 0
    n, d = v.numerator, v.denominator
    s = 700 - (n * d).bit_length(); s += s & 1; s = max(s, 0)
    r = math.isqrt((n * d) << s); exact = r * r == (n * d) << s
    return pack(False, Fraction(2 * r + (0 if exact else 1), 2 * d * (1 << (s // 2))))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['let same(x:cf128, rh:u64, rl:u64, ih:u64, il:u64, what:cstr, n:i64^) {',
     '    if x.real.hi != rh || x.real.lo != rl || x.imag.hi != ih || x.imag.lo != il { println("BAD ", what, " ", x.hex); n^ += 1 }',
     '}',
     'let near(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BAD ", what, " ", x.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
def same(expr, c, what):
    global count
    r, i = bits(c[0]), bits(c[1])
    L.append('    same(%s, 0x%x, 0x%x, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], i[0], i[1], what)); count += 1
for k in range(N):
    e = random.randint(-200, 200); w = random.choice([0, 0, 3, 60, 130])
    a = (rnd(e, e + 3), rnd(e - w, e)); b = (rnd(-50, 50), rnd(-50, 50))
    if k % 3 == 1: b = (b[1], b[0] * 4)
    if k % 5 == 2: b = (rnd(-3, 3), rnd(-120, -100))
    same('%s + %s' % (z(a), z(b)), add(a, b), '+ %d' % k)
    same('%s - %s' % (z(a), z(b)), sub(a, b), '- %d' % k)
    same('%s * %s' % (z(a), z(b)), mul(a, b), '* %d' % k)
    same('%s / %s' % (z(a), z(b)), div(a, b), '/ %d' % k)
    same('%s * %s' % (z(a), lit(b[0])), (fl(a[0] * b[0]), fl(a[1] * b[0])), '* f128 %d' % k)
    same('%s / %s' % (z(a), lit(b[0])), (fl(a[0] / b[0]), fl(a[1] / b[0])), '/ f128 %d' % k)
    same('conj(%s)' % z(a), (a[0], -a[1]), 'conj %d' % k)
    h = root(a[0] * a[0] + a[1] * a[1])
    L.append('    near(abs(%s), 0x%x, 0x%x, "abs %d", &bad)' % (z(a), h[0], h[1], k)); count += 1
    n2 = fl(fl(a[0] * a[0]) + fl(a[1] * a[1])); nb = bits(n2)
    L.append('    near(norm(%s), 0x%x, 0x%x, "norm %d", &bad)' % (z(a), nb[0], nb[1], k)); count += 1
# the ends of abs: no overflow where the norm has one, and the least
for e in (16383, 16000, -16382, -16494):
    a = (fl(rnd(e, e)), fl(rnd(max(e - 2, -16494), e)))             # a subnormal as it is kept
    v = a[0] * a[0] + a[1] * a[1]
    if v < Fraction(2) ** 32767:
        h = root(v)
        if h[0] >> 48 != 0x7fff:
            L.append('    near(abs(%s), 0x%x, 0x%x, "abs end %d", &bad)' % (z(a), h[0], h[1], e)); count += 1
L = ['''// cf128's arithmetic (#832): + - * / and abs of complex numbers of two f128s, %d results, against exact Fractions:
// each operator the f128 operations it is made of, each the nearest f128, the quotient by Smith's algorithm; abs the
// nearest f128 to the square root of the norm. Written by tools/cf128_ref.py %s %s
// out: 0 bad of %d''' % (count, sys.argv[1], sys.argv[2], count)] + L
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

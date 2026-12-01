"""tools/f128_reffn.py SEED N OUT: a Kelvin program that checks f128's functions, exp, log, sin and their kin, pow and
atan2, with #import <BigNum>, against Python's decimal at 90 digits: each the nearest f128 to the function's value"""
import sys, os, random
from fractions import Fraction
from decimal import Decimal, getcontext
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
getcontext().prec = 110
D = Decimal
def atan_small(x):                       # by its series, x small
    s = x; t = x; k = 1; x2 = x * x
    while abs(t) > D(10) ** -105:
        t = -t * x2; k += 2; s += t / k
    return s
def atan(x):
    n = 0
    while abs(x) > D('0.1'):
        x = x / (1 + (1 + x * x).sqrt()); n += 1
    return atan_small(x) * (2 ** n)
PI = 4 * (4 * atan_small(D(1) / 5) - atan_small(D(1) / 239))
def sincos(x):
    k = (x / (PI / 2)).to_integral_value(); r = x - k * (PI / 2)
    s = r; t = r; n = 1
    while abs(t) > D(10) ** -105:
        t = -t * r * r / ((n + 1) * (n + 2)); n += 2; s += t
    c = D(1); t = D(1); n = 0
    while abs(t) > D(10) ** -105:
        t = -t * r * r / ((n + 1) * (n + 2)); n += 2; c += t
    k = int(k) % 4
    return [(s, c), (c, -s), (-s, -c), (-c, s)][k]
F = {'exp': lambda x: x.exp(), 'log': lambda x: x.ln(), 'sin': lambda x: sincos(x)[0], 'cos': lambda x: sincos(x)[1],
     'tan': lambda x: sincos(x)[0] / sincos(x)[1], 'atan': atan, 'asin': lambda x: atan(x / (1 - x * x).sqrt()),
     'acos': lambda x: PI / 2 - atan(x / (1 - x * x).sqrt()), 'sinh': lambda x: (x.exp() - (-x).exp()) / 2,
     'cosh': lambda x: (x.exp() + (-x).exp()) / 2, 'tanh': lambda x: (x.exp() - (-x).exp()) / (x.exp() + (-x).exp()),
     'asinh': lambda x: (x + (x * x + 1).sqrt()).ln(), 'acosh': lambda x: (x + (x * x - 1).sqrt()).ln(),
     'atanh': lambda x: ((1 + x) / (1 - x)).ln() / 2}
def rnd(lo, hi):                         # an f128 of any bits between lo and hi in magnitude, with either sign
    v = Fraction(random.uniform(lo, hi)) * (1 + Fraction(random.getrandbits(60), 1 << 113))   # an f64's bits and 60 more below them
    return pack(random.random() < .5, v)
def dec_of(a):
    v = value(*a); return D(v.numerator) / D(v.denominator)
def bits_of(d):
    f = Fraction(d); return pack(f < 0, abs(f))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['#import <BigNum>', 'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
for k in range(N):
    for f in F:
        a = rnd(0.01, 30) if f in ('exp', 'sin', 'cos', 'tan', 'sinh', 'cosh', 'tanh', 'atan', 'asinh') else rnd(0.01, 0.99) if f in ('asin', 'acos', 'atanh') else rnd(1.01, 50) if f == 'acosh' else rnd(0.01, 1e6)
        if f in ('log', 'acosh'): a = (a[0] & (2 ** 63 - 1), a[1])
        r = bits_of(F[f](dec_of(a)))
        L.append('    same(%s(%s), 0x%x, 0x%x, "%s %d", &bad)' % (f, lit(a), r[0], r[1], f, k)); count += 1
    a = rnd(0.1, 50); a = (a[0] & (2 ** 63 - 1), a[1]); b = rnd(0.1, 8)
    r = bits_of((dec_of(b) * dec_of(a).ln()).exp())
    L.append('    same(pow(%s, %s), 0x%x, 0x%x, "pow %d", &bad)' % (lit(a), lit(b), r[0], r[1], k)); count += 1
    y = rnd(0.1, 50); x = rnd(0.1, 50); dy, dx = dec_of(y), dec_of(x)
    t = atan(dy / dx) if dx > 0 else atan(dy / dx) + (PI if dy >= 0 else -PI)
    r = bits_of(t)
    L.append('    same(atan2(%s, %s), 0x%x, 0x%x, "atan2 %d", &bad)' % (lit(y), lit(x), r[0], r[1], k)); count += 1
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

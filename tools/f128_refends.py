"""tools/f128_refends.py SEED N OUT: a Kelvin program that checks the ends of f128's cbrt, log1p, expm1, hypot and whole
powers, with #import <BigNum>, which tools/f128_refgap.py's ranges leave out, against Python's decimal at 400 digits:
numbers past 2^300 and below 2^-300, log1p past 2^400, where 1 + x is not whole, and near -1, expm1 to the greatest
that has a number, hypot at the range's two ends, whole powers of any f128, and subnormals"""
import sys, os, random
from fractions import Fraction
from decimal import Decimal, getcontext
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
getcontext().prec = 400; getcontext().Emax = 10 ** 9; getcontext().Emin = -10 ** 9
D = Decimal
def rf(blo, bhi, neg=False):
    v = Fraction((1 << 112) | random.getrandbits(112), 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return pack(neg, v)
def dec_of(a):
    v = value(*a); return D(v.numerator) / D(v.denominator)
def bits_of(d):
    f = Fraction(d); return (0, 0) if f == 0 else pack(f < 0, abs(f))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['#import <BigNum>', 'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
def same(expr, r, what):
    global count
    L.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
for k in range(N):
    a = rf(*random.choice([(301, 16383), (-16382, -301)]), neg=random.random() < .5)          # cbrt of the far ones
    da = dec_of(a); c = abs(da) ** (D(1) / 3); same('cbrt(%s)' % lit(a), bits_of(c if da > 0 else -c), 'cbrt far %d' % k)
    a = rf(*random.choice([(301, 399), (400, 600), (1000, 16383)]))                           # log1p past 2^300, and past 2^400 where 1 + x is not whole
    same('log1p(%s)' % lit(a), bits_of((1 + dec_of(a)).ln()), 'log1p far %d' % k)
    a = rf(-1, -1, True); a = (a[0], a[1])                                                    # log1p near -1: x in (-1, -0.5)
    same('log1p(%s)' % lit(a), bits_of((1 + dec_of(a)).ln()), 'log1p near -1 %d' % k)
    a = rf(*random.choice([(7, 13), (3, 6)]), neg=random.random() < .5)                       # expm1 of the great: to e^11356, and -1 below
    if dec_of(a) < 11356: same('expm1(%s)' % lit(a), bits_of(dec_of(a).exp() - 1), 'expm1 far %d' % k)
    e = random.choice([16000, 16382, -16382, -16400]); a = rf(e, min(e + 1, 16382)); b = rf(e - random.choice([0, 3, 120, 121, 200]), e - 0)
    h = (dec_of(a) ** 2 + dec_of(b) ** 2).sqrt()
    if h < D(2) ** 16384: same('hypot(%s, %s)' % (lit(a), lit(b)), bits_of(h), 'hypot far %d' % k)
    a = rf(-16382, 16383); n = random.choice([63, 64, -63, -64, 33, -33])
    v = value(*a) ** n
    if Fraction(1, 2 ** 16300) < v < Fraction(2 ** 16300): same('%s ** (%d)' % (lit(a), n), bits_of(v), '** whole far %d' % k)
# a subnormal's cube root and logarithm
for hi, lo in ((0, 1), (0, 12345), (0x0000100000000000, 7)):
    v = value(hi, lo); d = D(v.numerator) / D(v.denominator)
    same('cbrt(%s)' % lit((hi, lo)), bits_of(d ** (D(1) / 3)), 'cbrt sub')
    same('log2(%s)' % lit((hi, lo)), bits_of(d.ln() / D(2).ln()), 'log2 sub')
    same('log10(%s)' % lit((hi, lo)), bits_of(d.ln() / D(10).ln()), 'log10 sub')
    same('log1p(%s)' % lit((hi, lo)), (hi, lo), 'log1p sub')
    same('expm1(%s)' % lit((hi, lo)), (hi, lo), 'expm1 sub')
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

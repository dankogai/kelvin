"""tools/f128_refgap.py SEED N OUT: a Kelvin program that checks f128's % against exact Fractions, and its ** and
cbrt, log2, log10, expm1, log1p and hypot, with #import <BigNum>, against Python's decimal at 200 digits: % exact,
x ** n of a whole n exact too, and each of the others the nearest f128 to the function's value"""
import sys, os, random
from fractions import Fraction
from decimal import Decimal, getcontext
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
getcontext().prec = 200
D = Decimal
def rf(blo, bhi, neg=None):              # an f128 of any 113 bits, its top bit's power of 2 from blo to bhi
    f = random.getrandbits(112) if random.random() < .7 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, random.getrandbits(30)])
    v = Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** random.randint(blo, bhi)
    return pack(random.random() < .5 if neg is None else neg, v)
def sub():                               # a subnormal
    hi, lo = random.getrandbits(48) >> random.randint(0, 47), random.getrandbits(64)
    return ((random.getrandbits(1) << 63) | hi, lo or 1)
def dec_of(a):
    v = value(*a); return D(v.numerator) / D(v.denominator)
def bits_of(d):                          # the nearest f128 to a Decimal or a Fraction, a zero's sign plus
    f = Fraction(d)
    return (0, 0) if f == 0 else pack(f < 0, abs(f))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def fmod(a, b):                          # exact: of a's sign
    x, y = value(*a), value(*b); q = abs(x) / abs(y); r = abs(x) - (q.numerator // q.denominator) * abs(y)
    neg = a[0] >> 63
    return (neg << 63, 0) if r == 0 else pack(bool(neg), r)
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['#import <BigNum>', 'let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
def same(expr, r, what):
    global count
    L.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
for k in range(N):
    for j in range(4):                   # %: near, far, very far, and of subnormals
        e = random.randint(-200, 200)
        gap = [random.randint(-3, 14), random.randint(15, 300), random.randint(300, 32000), random.randint(0, 100)][j]
        a = rf(max(-16300, min(16300, e + gap)), max(-16300, min(16300, e + gap))); b = rf(e, e)
        if j == 2: b = rf(-16382, -16300); a = rf(-16300 + gap // 2, 16383)
        if j == 3 and k % 2: b = sub(); a = rf(-16382, -16382 + gap)
        if j == 3 and k % 4 == 2: a = sub(); b = sub()
        same('%s %% %s' % (lit(a), lit(b)), fmod(a, b), '%% %d.%d' % (k, j))
    a = rf(-40, 40); b = rf(-2, 2); m = random.randint(1, 20)
    same('%s %% %d' % (lit(a), m), fmod(a, pack(False, Fraction(m))), '%% int %d' % k)
    a = rf(-6, 6, False); b = rf(-4, 3)
    same('%s ** %s' % (lit(a), lit(b)), bits_of((dec_of(b) * dec_of(a).ln()).exp()), '** %d' % k)
    for j in range(3):                   # to a whole number: exact Fractions, and the nearest always
        n = random.choice([-1, 2, 3, -2]) if j == 0 else random.randint(-64, 64) or 5
        w = rf(-100, 100)
        same('%s ** %d' % (lit(w), n) if n >= 0 else '%s ** (%d)' % (lit(w), n), bits_of(value(*w) ** n), '** whole %d.%d' % (k, j))
    a = rf(random.choice([-300, -40, -3]), random.choice([3, 40, 300]))
    da = dec_of(a); c = abs(da) ** (D(1) / 3)
    same('cbrt(%s)' % lit(a), bits_of(c if da > 0 else -c), 'cbrt %d' % k)
    a = rf(random.choice([-16000, -200, -3]), random.choice([3, 200, 16000]), False)
    same('log2(%s)' % lit(a), bits_of(dec_of(a).ln() / D(2).ln()), 'log2 %d' % k)
    same('log10(%s)' % lit(a), bits_of(dec_of(a).ln() / D(10).ln()), 'log10 %d' % k)
    a = rf(random.choice([-118, -60, -10, -2]), random.choice([-1, 2, 6]))
    same('expm1(%s)' % lit(a), bits_of(dec_of(a).exp() - 1), 'expm1 %d' % k)
    a = rf(random.choice([-118, -60, -10, -2]), random.choice([-2, -1, 6, 300]))
    if dec_of(a) <= -1: a = (a[0] & (2 ** 63 - 1), a[1])
    same('log1p(%s)' % lit(a), bits_of((1 + dec_of(a)).ln()), 'log1p %d' % k)
    e = random.choice([-16000, -100, 0, 100, 8000]); a = rf(e, e + random.randint(0, 3)); b = rf(e - random.choice([0, 1, 5, 60, 119]), e)
    same('hypot(%s, %s)' % (lit(a), lit(b)), bits_of((dec_of(a) ** 2 + dec_of(b) ** 2).sqrt()), 'hypot %d' % k)
# the whole ones: exact cubes, powers of 2 and of 10
for n in (2, 3, 7, 10, 12345, 2 ** 37 - 1):
    same('cbrt(f128(%d) * f128(%d) * f128(%d))' % (n, n, n) if n < 10 ** 6 else 'cbrt(%s)' % lit(pack(False, Fraction(n ** 3))), pack(False, Fraction(n)), 'cbrt of %d cubed' % n)
for e in (-16494, -1000, -1, 1, 77, 16383):
    same('log2(%s)' % lit(pack(False, Fraction(2) ** e)), pack(e < 0, Fraction(abs(e))), 'log2 of 2 to %d' % e)
for e in (1, 2, 5, 22, 34):
    same('log10(%s)' % lit(pack(False, Fraction(10) ** e)), pack(False, Fraction(e)), 'log10 of 10 to %d' % e)
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

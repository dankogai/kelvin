"""tools/f128_refdiv.py SEED N OUT: a Kelvin program that checks f128's / and square root where their steps are tried
hardest, against exact Fractions and Python's integer square root: significands of all ones, of ones at the top, of
one bit, quotients that are whole, squares and their neighbours, and N more of any bits"""
import sys, os, random, math
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
ONES = (1 << 112) - 1
PAT = [0, 1, 2, ONES, ONES - 1, ((1 << 62) - 1) << 50, ((1 << 63) - 1) << 49, (1 << 50) - 1, 1 << 50, 1 << 49, (1 << 111), (1 << 111) + 1,
       ((1 << 56) - 1) << 56, 0x5555555555555555555555555555, 0xaaaaaaaaaaaaaaaaaaaaaaaaaaaa]
def num(f, e, neg=False): return pack(neg, Fraction((1 << 112) | f, 1 << 112) * Fraction(2) ** e)
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def div(a, b): return pack((a[0] >> 63) != (b[0] >> 63), abs(value(*a)) / abs(value(*b)))
def root(a):
    v = value(*a); n, d = v.numerator, v.denominator      # sqrt(n/d) = sqrt(n*d)/d, to 600 bits and a sticky one
    s = 600 - (n * d).bit_length(); s += s & 1; s = max(s, 0)
    r = math.isqrt((n * d) << s); exact = r * r == (n * d) << s
    return pack(False, Fraction(2 * r + (0 if exact else 1), 2 * d * (1 << (s // 2))))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) {',
     '    if x.hi != hi || x.lo != lo { println("BAD ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 }',
     '}', 'let main():i32 {', '    var bad:i64 = 0']
count = 0
def same(expr, r, what):
    global count
    L.append('    same(%s, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], what)); count += 1
for i, f in enumerate(PAT):                  # each pattern by each
    for j, g in enumerate(PAT):
        a, b = num(f, random.randint(-40, 40), random.random() < .3), num(g, random.randint(-40, 40))
        same('%s / %s' % (lit(a), lit(b)), div(a, b), '/ %d.%d' % (i, j))
for i, f in enumerate(PAT):                  # each pattern's root, of an even power and an odd
    for e in (random.randint(-30, 30) * 2, random.randint(-30, 30) * 2 + 1, -16382, 16383):
        a = num(f, e)
        same('(%s).sqrt()' % lit(a), root(a), 'sqrt %d of %d' % (i, e))
for k in range(N):
    b = num(random.choice(PAT + [random.getrandbits(112)] * 6), random.randint(-60, 60))
    q = random.choice([1, 2, 3, 5, 7, 10, random.getrandbits(20) | 1, random.getrandbits(56) | 1])
    vb = abs(value(*b)) * q
    if vb.numerator.bit_length() - vb.denominator.bit_length() < 16000 and (vb.numerator << 16494) % vb.denominator == 0 and (vb.numerator * (1 << 200) // vb.denominator).bit_length() - 200 <= 16384:
        a = pack(False, vb)
        if abs(value(*a)) == vb: same('%s / %s' % (lit(a), lit(b)), div(a, b), '/ whole %d' % k)   # a quotient that is whole
        up = (a[0], a[1] + 1) if a[1] < 2 ** 64 - 1 else a
        same('%s / %s' % (lit(up), lit(b)), div(up, b), '/ next %d' % k)                            # and of the next f128
    a = num(random.getrandbits(112), random.randint(-16382, 16383)); b = num(random.getrandbits(112), random.randint(-16382, 16383), random.random() < .5)
    same('%s / %s' % (lit(a), lit(b)), div(a, b), '/ any %d' % k)
    m = random.getrandbits(random.choice([20, 40, 56])) | 1
    sq = pack(False, Fraction(m * m) * Fraction(2) ** (2 * random.randint(-50, 50)))
    same('(%s).sqrt()' % lit(sq), root(sq), 'sqrt square %d' % k)
    for d in (1, -1):
        nb = (sq[0], sq[1] + d) if 0 < sq[1] < 2 ** 64 - 1 else sq
        same('(%s).sqrt()' % lit(nb), root(nb), 'sqrt beside %d' % k)
    a = num(random.getrandbits(112), random.randint(-16382, 16383))
    same('(%s).sqrt()' % lit(a), root(a), 'sqrt any %d' % k)
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

"""tools/f128_refar.py SEED N OUT: a Kelvin program that checks f128's + - * / and square root against exact Fractions"""
import sys, os, random, math
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
INF, NAN = 'inf', 'nan'
def kind(hi, lo):
    e = (hi >> 48) & 0x7fff; f = ((hi & ((1 << 48) - 1)) << 64) | lo
    return NAN if e == 0x7fff and f else INF if e == 0x7fff else 'zero' if e == 0 and f == 0 else 'num'
def bits(neg, v):                        # of a Fraction's magnitude, or 'inf'/'nan'
    if v == NAN: return (0x7fff8 << 44, 0)
    if v == INF: return ((int(neg) << 63) | (0x7fff << 48), 0)
    return pack(neg, v)
def rnd():
    r = random.random()
    e = random.choice([random.randint(1, 0x7ffe), random.randint(16383 - 130, 16383 + 130), random.randint(16383 - 3, 16383 + 3), 0, 0x7fff if r < .08 else 1, random.randint(1, 120), random.randint(0x7ffe - 120, 0x7ffe)])
    f = random.getrandbits(112) if random.random() < .6 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, (1 << 111) + 1, random.getrandbits(20), random.getrandbits(60) << 52])
    if e == 0x7fff and random.random() < .7: f = 0
    hi = (random.getrandbits(1) << 63) | (e << 48) | (f >> 64)
    return hi, f & (2 ** 64 - 1)
def op(o, a, b):                         # the result's bits, IEEE's
    ka, kb = kind(*a), kind(*b); na, nb = a[0] >> 63, b[0] >> 63
    if ka == NAN or kb == NAN: return bits(0, NAN)
    if o == '-': nb ^= 1; o = '+'
    if o == '+':
        if ka == INF: return bits(0, NAN) if kb == INF and na != nb else bits(na, INF)
        if kb == INF: return bits(nb, INF)
        v = (-1 if na else 1) * abs(value(*a)) + (-1 if nb else 1) * abs(value(*b))
        if v == 0: return bits(na and nb if ka == 'zero' and kb == 'zero' else 0, Fraction(0))
        return bits(v < 0, abs(v))
    neg = na ^ nb
    if o == '*':
        if ka == INF or kb == INF: return bits(0, NAN) if 'zero' in (ka, kb) else bits(neg, INF)
        return bits(neg, abs(value(*a)) * abs(value(*b)))
    if ka == INF: return bits(0, NAN) if kb == INF else bits(neg, INF)
    if kb == INF: return bits(neg, Fraction(0))
    if kb == 'zero': return bits(0, NAN) if ka == 'zero' else bits(neg, INF)
    return bits(neg, abs(value(*a)) / abs(value(*b)))
def root(a):
    k = kind(*a); neg = a[0] >> 63
    if k == NAN: return bits(0, NAN)
    if k == 'zero': return a
    if neg: return bits(0, NAN)
    if k == INF: return a
    v = value(*a); n, d = v.numerator, v.denominator      # sqrt(n/d) = sqrt(n*d)/d, to 300 bits and a sticky one
    s = 600 - (n * d).bit_length(); s += s & 1; s = max(s, 0)
    r = math.isqrt((n * d) << s); exact = r * r == (n * d) << s
    w = Fraction(2 * r + (0 if exact else 1), 2 * d * (1 << (s // 2)))   # between r and r+1 where it is not exact
    return pack(False, w)
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) {',
     '    let nan = ((hi >> 48) & 0x7fff) == 0x7fff && ((hi << 16) != 0 || lo != 0)',
     '    if nan ? !x.isNaN : (x.hi != hi || x.lo != lo) { println("BAD ", what, " ", x.hi.hex, " ", x.lo.hex, " want ", hi.hex, " ", lo.hex); n^ += 1 }',
     '}', 'let main():i32 {', '    var bad:i64 = 0']
count = 0
for k in range(N):
    a, b = rnd(), rnd()
    if random.random() < .3: b = (a[0] ^ (random.getrandbits(1) << 63), a[1] ^ random.choice([0, 0, 1, 2, 1 << 40]))        # near a
    if random.random() < .2: e = ((a[0] >> 48) & 0x7fff) + random.randint(-116, 116); b = (b[0] & ~(0x7fff << 48) | (min(max(e, 0), 0x7ffe) << 48), b[1])
    for o in '+-*/':
        r = op(o, a, b)
        L.append('    same(%s %s %s, 0x%x, 0x%x, "%s %d", &bad)' % (lit(a), o, lit(b), r[0], r[1], o, k)); count += 1
    r = root(a); L.append('    same((%s).sqrt(), 0x%x, 0x%x, "sqrt %d", &bad)' % (lit(a), r[0], r[1], k)); count += 1
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

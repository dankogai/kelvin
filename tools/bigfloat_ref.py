"""tools/bigfloat_ref.py SEED N OUT [BITS]: a Kelvin program that checks BigFloat's and CBF's arithmetic and functions
at BigFloat's own precision, 256 bits where none is written, against exact Fractions and mpmath at 1200 bits: each
result the nearest BigFloat of that many bits. It needs Python's mpmath"""
import sys, random, math
from fractions import Fraction
import mpmath
mpmath.mp.prec = 1200
BITS = int(sys.argv[4]) if len(sys.argv) > 4 else 256
def rnd(blo, bhi, bits=None):
    bits = bits or BITS
    m = random.getrandbits(bits) | (1 << (bits - 1)) | 1
    if random.random() < .2: m = random.getrandbits(random.randint(1, 60)) | 1
    v = Fraction(m) * Fraction(2) ** (random.randint(blo, bhi) - m.bit_length())
    return v if random.random() < .5 else -v
def near(v, bits=None):                  # the nearest of BITS bits to a Fraction, a tie to the even: (sign, exponent, mantissa)
    bits = bits or BITS
    if v == 0: return (1, 0, 0)
    s = -1 if v < 0 else 1; v = abs(v)
    e = v.numerator.bit_length() - v.denominator.bit_length()
    if Fraction(2) ** e > v: e -= 1      # 2^e <= v < 2^(e + 1)
    q = v / Fraction(2) ** (e - bits + 1)
    m = q.numerator // q.denominator; r = q - m
    if r > Fraction(1, 2) or (r == Fraction(1, 2) and m & 1): m += 1
    x = e - bits + 1
    while m and m % 2 == 0: m //= 2; x += 1
    return (s, x, m)
def lit(v):                              # a BigFloat of a Fraction that fits BITS bits, exactly
    s, x, m = near(v); return 'BigFloat(%d, %d, %dn)' % (s, x, m)
def mp(v): return mpmath.mpf(v.numerator) / mpmath.mpf(v.denominator)
def frac(m):
    sign, man, exp, bc = m._mpf_
    v = Fraction(int(man)) * Fraction(2) ** int(exp)
    return -v if sign else v
def root(v):
    n, d = v.numerator, v.denominator
    s = 4 * BITS + 40 - (n * d).bit_length(); s += s & 1; s = max(s, 0)
    r = math.isqrt((n * d) << s); exact = r * r == (n * d) << s
    return Fraction(2 * r + (0 if exact else 1), 2 * d * (1 << (s // 2)))
F = {'exp': mpmath.exp, 'log': mpmath.log, 'sin': mpmath.sin, 'cos': mpmath.cos, 'tan': mpmath.tan, 'asin': mpmath.asin,
     'acos': mpmath.acos, 'atan': mpmath.atan, 'sinh': mpmath.sinh, 'cosh': mpmath.cosh, 'tanh': mpmath.tanh,
     'asinh': mpmath.asinh, 'acosh': mpmath.acosh, 'atanh': mpmath.atanh}
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['#import <BigNum>',
     'let same(x:lent BigFloat, want:lent BigFloat, what:cstr, n:i64^) { if x != want { println("BAD ", what, " ", x.hex, " want ", want.hex); n^ += 1 } }',
     'let both(z:lent CBF, real:lent BigFloat, imag:lent BigFloat, what:cstr, n:i64^) { if z.real != real || z.imag != imag { println("BAD ", what, " ", z.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
if BITS != 256: L.append('    BigFloat.precision = %d' % BITS)
count = 0
def same(expr, v, what):
    global count
    s, x, m = near(v)
    L.append('    same(%s, BigFloat(%d, %d, %dn), "%s", &bad)' % (expr, s, x, m, what)); count += 1
def both(expr, w, what):
    global count
    a, b = near(frac(w.real)), near(frac(w.imag))
    L.append('    both(%s, BigFloat(%d, %d, %dn), BigFloat(%d, %d, %dn), "%s", &bad)' % ((expr,) + a + b + (what,))); count += 1
for k in range(N):
    a, b = rnd(-40, 40), rnd(-40, 40)
    same('%s + %s' % (lit(a), lit(b)), a + b, '+ %d' % k)
    same('%s - %s' % (lit(a), lit(b)), a - b, '- %d' % k)
    same('%s * %s' % (lit(a), lit(b)), a * b, '* %d' % k)
    same('%s / %s' % (lit(a), lit(b)), a / b, '/ %d' % k)
    same('sqrt(%s)' % lit(abs(a)), root(abs(a)), 'sqrt %d' % k)
    for f in F:
        x = rnd(-4, 3)
        if f in ('asin', 'acos', 'atanh'): x = rnd(-6, -1)
        if f == 'log': x = abs(rnd(-30, 30))
        if f == 'acosh': x = abs(rnd(1, 6))
        same('%s(%s)' % (f, lit(x)), frac(F[f](mp(x))), '%s %d' % (f, k))
    x, y = abs(rnd(-3, 3)), rnd(-3, 2)
    same('pow(%s, %s)' % (lit(x), lit(y)), frac(mpmath.power(mp(x), mp(y))), 'pow %d' % k)
    same('atan2(%s, %s)' % (lit(y), lit(x)), frac(mpmath.atan2(mp(y), mp(x))), 'atan2 %d' % k)
    if k % 2 == 0:
        c = (rnd(-3, 2), rnd(-3, 2)); z = 'CBF(%s, %s)' % (lit(c[0]), lit(c[1])); mz = mpmath.mpc(mp(c[0]), mp(c[1]))
        for f in ('exp', 'log', 'sqrt', 'sin', 'cos', 'atan', 'tanh', 'asinh'):
            g = mpmath.sqrt if f == 'sqrt' else F[f]
            both('%s(%s)' % (f, z), g(mz), 'CBF %s %d' % (f, k))
head = '''// BigFloat's and CBF's arithmetic and functions at BigFloat's precision, %d bits%s (#834), %d results against
// exact Fractions and mpmath at 1200 bits: each the nearest BigFloat of that many bits. Written by
// tools/bigfloat_ref.py %s
// out: 0 bad of %d''' % (BITS, ' where none is written' if BITS == 256 else '', count, ' '.join(sys.argv[1:3] + sys.argv[4:5]), count)
L = [head] + L + ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

"""tools/cf128_reffn.py SEED N OUT: a Kelvin program that checks cf128's functions, exp, log, sqrt, the sines and
their inverses, pow and arg, with #import <BigNum>, against mpmath at 400 bits: each part the nearest f128 to the
function's. It needs Python's mpmath"""
import sys, os, random
from fractions import Fraction
import mpmath
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
mpmath.mp.prec = 400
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
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['#import <BigNum>',
     'let same(x:cf128, rh:u64, rl:u64, ih:u64, il:u64, what:cstr, n:i64^) {',
     '    if x.real.hi != rh || x.real.lo != rl || x.imag.hi != ih || x.imag.lo != il { println("BAD ", what, " ", x.hex); n^ += 1 }',
     '}',
     'let near(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BAD ", what, " ", x.hex); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
def same(expr, w, what):
    global count
    r, i = bits(frac(w.real)), bits(frac(w.imag))
    L.append('    same(%s, 0x%x, 0x%x, 0x%x, 0x%x, "%s", &bad)' % (expr, r[0], r[1], i[0], i[1], what)); count += 1
for k in range(N):
    for f in F:
        lo, hi = random.choice([(-3, 2), (-3, 2), (-40, -10), (-1, 4)])
        if f in ('exp', 'sinh', 'cosh', 'tanh', 'sin', 'cos', 'tan') and hi > 2: hi = 3
        c = (rf(lo, hi), rf(lo, hi))
        if k % 4 == 3: c = (rf(lo, hi), rf(lo - 30, lo - 20))          # near the real axis
        same('%s(%s)' % (f, z(c)), F[f](mpc(c)), '%s %d' % (f, k))
    a = (rf(-2, 2), rf(-2, 2)); b = (rf(-2, 1), rf(-2, 1))
    same('pow(%s, %s)' % (z(a), z(b)), mpmath.power(mpc(a), mpc(b)), 'pow %d' % k)
    x = rf(-2, 1)
    same('pow(%s, %s)' % (z(a), lit(x)), mpmath.power(mpc(a), mp(x)), 'pow f128 %d' % k)
    same('%s ** %s' % (lit(abs(x)), z(b)), mpmath.power(mp(abs(x)), mpc(b)), '** %d' % k)
    g = bits(frac(mpmath.atan2(mp(a[1]), mp(a[0]))))
    L.append('    near(arg(%s), 0x%x, 0x%x, "arg %d", &bad)' % (z(a), g[0], g[1], k)); count += 1
L = ['''// cf128's functions (#833): exp, log, sqrt, the sines and their inverses, pow and arg, with #import <BigNum>, %d
// results against mpmath at 400 bits: each part the nearest f128 to the function's. Written by tools/cf128_reffn.py
// %s %s
// out: 0 bad of %d''' % (count, sys.argv[1], sys.argv[2], count)] + L
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

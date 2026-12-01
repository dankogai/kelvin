"""tools/cbi_ref.py SEED N OUT: a Kelvin program that checks CBI's + - * / % ** and gcd against Python's integers"""
import sys, random
from fractions import Fraction
def lit(x): return '%dn' % x if x >= 0 else '-%dn' % -x
def z(a): return 'CBI(%s, %s)' % (lit(a[0]), lit(a[1]))
def mul(a, b): return (a[0] * b[0] - a[1] * b[1], a[0] * b[1] + a[1] * b[0])
def sub(a, b): return (a[0] - b[0], a[1] - b[1])
def cut(n, d): return int(Fraction(n, d))                    # toward zero
def quo(a, b):                                               # a / b, each part cut toward zero
    d = b[0] * b[0] + b[1] * b[1]
    return (cut(a[0] * b[0] + a[1] * b[1], d), cut(a[1] * b[0] - a[0] * b[1], d))
def near(a, b):                                              # the nearest, a half up: another rule than Kelvin's
    d = b[0] * b[0] + b[1] * b[1]
    return ((2 * (a[0] * b[0] + a[1] * b[1]) + d) // (2 * d), (2 * (a[1] * b[0] - a[0] * b[1]) + d) // (2 * d))
def gcd(a, b):
    while b != (0, 0): a, b = b, sub(a, mul(near(a, b), b))
    while not (a == (0, 0) or (a[0] > 0 and a[1] >= 0)): a = (-a[1], a[0])
    return a
def part(bits):
    r = random.random()
    if r < .08: return random.choice([0, 1, -1, 2, -2])
    if r < .16: return random.choice([1, -1]) * (2 ** random.choice([63, 64, 127, 128]) + random.choice([-1, 0, 1]))
    return random.randint(-2 ** random.randint(1, bits), 2 ** random.randint(1, bits))
def num(bits): return (part(bits), part(bits))
seed, n, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
random.seed(seed)
L = []; k = 0
def same(expr, want, what):
    global k
    L.append('    same(%s, %s, %s, "%s", &bad)' % (expr, lit(want[0]), lit(want[1]), what)); k += 1
for i in range(n):
    a, b = num(200), num(200)
    same('%s + %s' % (z(a), z(b)), (a[0] + b[0], a[1] + b[1]), '+ %d' % i)
    same('%s - %s' % (z(a), z(b)), sub(a, b), '- %d' % i)
    same('%s * %s' % (z(a), z(b)), mul(a, b), '* %d' % i)
    while True:
        a, b = num(260), num(random.choice([3, 40, 100, 200]))
        if b != (0, 0): break
    q = quo(a, b)
    same('%s / %s' % (z(a), z(b)), q, '/ %d' % i)
    same('%s %% %s' % (z(a), z(b)), sub(a, mul(q, b)), '%% %d' % i)
    if i % 4 == 0:
        m = part(90) or 3
        same('%s / %s' % (z(a), lit(m)), (cut(a[0], m), cut(a[1], m)), '/ BigInt %d' % i)
        same('%s %% (%s)' % (z(a), lit(m)), (a[0] - cut(a[0], m) * m, a[1] - cut(a[1], m) * m), '%% BigInt %d' % i)
        same('(%s) / %s' % (lit(m), z(b)), quo((m, 0), b), 'BigInt / %d' % i)
    g = num(random.choice([2, 30, 90])); a, b = mul(g, num(random.choice([4, 60, 150]))), mul(g, num(random.choice([4, 60, 150])))
    same('gcd(%s, %s)' % (z(a), z(b)), gcd(a, b), 'gcd %d' % i)
    a, b = num(180), num(180)
    same('gcd(%s, %s)' % (z(a), z(b)), gcd(a, b), 'gcd any %d' % i)
    if i % 3 == 0:
        a = num(40); e = random.randint(0, 25); p = (1, 0)
        for _ in range(e): p = mul(p, a)
        same('%s ** %d' % (z(a), e), p, '** %d' % i)
H = ['''// CBI's arithmetic (#820): + - * / %% ** and gcd of Gaussian integers of any size, %d of them, against Python's
// integers: a / b cut toward zero in each part, a %% b what it leaves, gcd the one of real > 0 and imag >= 0.
// Written by tools/cbi_ref.py %d %d
// out: 0 bad of %d
#import <BigNum>
let same(x:lent CBI, real:lent BigInt, imag:lent BigInt, what:cstr, n:i64^) {
    if x.real != real || x.imag != imag { println("BAD ", what, " ", x, " want ", CBI(real, imag)); n^ += 1 }
}
let main():i32 {
    var bad:i64 = 0''' % (k, seed, n, k)]
open(out, 'w').write('\n'.join(H + L + ['    println(bad, " bad of %d")' % k, '    return 0', '}']) + '\n')

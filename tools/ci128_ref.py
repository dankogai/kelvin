"""tools/ci128_ref.py SEED N OUT: a Kelvin program that checks ci128's + - * / % ** and gcd against exact integers,
as tools/ci64_ref.py checks ci64's; a number past an i64 is written as i128(text)"""
import sys, random
from fractions import Fraction
MAX = 2 ** 127 - 1; MIN = -2 ** 127
def fits(*v): return all(MIN <= x <= MAX for x in v)
def lit(x): return 'i128.min' if x == MIN else str(x) if -2 ** 31 < x < 2 ** 31 else 'i128("%d")' % x
def z(a): return 'ci128(%s, %s)' % (lit(a[0]), lit(a[1]))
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
    if r < .14 and bits >= 127: return random.choice([MAX, MIN, MAX - 1, MIN + 1])
    return random.randint(-2 ** random.randint(1, bits), 2 ** random.randint(1, bits)) if bits < 127 else max(MIN, min(MAX, random.randint(-2 ** random.randint(1, 127), 2 ** random.randint(1, 127))))
def num(bits): return (part(bits), part(bits))
seed, n, out = int(sys.argv[1]), int(sys.argv[2]), sys.argv[3]
random.seed(seed)
L = []; k = 0
def same(expr, want, what):
    global k
    L.append('    same(%s, %s, %s, "%s", &bad)' % (expr, lit(want[0]), lit(want[1]), what)); k += 1
for i in range(n):
    a, b = num(125), num(125)
    same('%s + %s' % (z(a), z(b)), (a[0] + b[0], a[1] + b[1]), '+ %d' % i)
    same('%s - %s' % (z(a), z(b)), sub(a, b), '- %d' % i)
    a, b = num(62), num(62)
    same('%s * %s' % (z(a), z(b)), mul(a, b), '* %d' % i)
    while True:
        a, b = num(127), num(random.choice([3, 40, 61, 62, 63, 64, 90, 127]))
        if b == (0, 0): continue
        q = quo(a, b); r = sub(a, mul(q, b))
        if fits(*q) and fits(*r): break
    same('%s / %s' % (z(a), z(b)), q, '/ %d' % i)
    same('%s %% %s' % (z(a), z(b)), r, '%% %d' % i)
    if i % 4 == 0:
        m = part(90) or 3
        same('%s / %s' % (z(a), lit(m)), (cut(a[0], m), cut(a[1], m)), '/ i64 %d' % i)
        same('%s %% %s' % (z(a), lit(m)), (a[0] - cut(a[0], m) * m, a[1] - cut(a[1], m) * m), '%% i64 %d' % i)
        q = quo((m, 0), b)
        same('%s / %s' % (lit(m) if m >= 0 else '(%s)' % lit(m), z(b)), q, 'i64 / %d' % i)
    g = num(random.choice([2, 8, 40])); a, b = mul(g, num(random.choice([4, 40, 80]))), mul(g, num(random.choice([4, 40, 80])))
    same('gcd(%s, %s)' % (z(a), z(b)), gcd(a, b), 'gcd %d' % i)
    a, b = num(126), num(126)
    same('gcd(%s, %s)' % (z(a), z(b)), gcd(a, b), 'gcd any %d' % i)
    if i % 3 == 0:
        a = num(8); e = random.randint(0, 14); p = (1, 0)
        for _ in range(e): p = mul(p, a)
        if fits(*p): same('%s ** %d' % (z(a), e), p, '** %d' % i)
# the ends: a quotient whose reckoning passes an i128's sum, and gcd of the greatest
same('%s / %s' % (z((MIN, MIN)), z((MIN, MIN))), (1, 0), '/ ends')
same('%s %% %s' % (z((MIN, MIN)), z((MIN, MIN))), (0, 0), '% ends')
same('%s / %s' % (z((MAX, MIN)), z((MIN, MAX))), quo((MAX, MIN), (MIN, MAX)), '/ ends 2')
same('gcd(%s, %s)' % (z((MAX, MAX)), z((MAX, 0))), gcd((MAX, MAX), (MAX, 0)), 'gcd ends')
H = ['''// ci128's arithmetic (#830): + - * / %% ** and gcd of Gaussian integers, %d of them, against exact integers in
// Python: a / b cut toward zero in each part, a %% b what it leaves, gcd the one of real > 0 and imag >= 0.
// Written by tools/ci128_ref.py %d %d
// out: 0 bad of %d
let same(x:ci128, real:i128, imag:i128, what:cstr, n:i64^) {
    if x.real != real || x.imag != imag { println("BAD ", what, " ", x, " want ", ci128(real, imag)); n^ += 1 }
}
let main():i32 {
    var bad:i64 = 0''' % (k, seed, n, k)]
open(out, 'w').write('\n'.join(H + L + ['    println(bad, " bad of %d")' % k, '    return 0', '}']) + '\n')

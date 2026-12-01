"""tools/f128_refattr.py SEED N OUT: a Kelvin program that checks f128's attributes, x.hex, x.exponent, x.significand,
x.floor() and its kin, f128(sign, exponent, significand) and the type's constants, against exact Fractions"""
import sys, os, random, math
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value, dec
def hexof(hi, lo):
    neg = hi >> 63; e = (hi >> 48) & 0x7fff; f = ((hi & ((1 << 48) - 1)) << 64) | lo
    if e == 0x7fff: return 'nan' if f else ('-inf' if neg else '+inf')
    s = '-' if neg else '+'
    if e == 0 and f == 0: return s + '0x0p0'
    m = f if e == 0 else f | (1 << 112); q = (1 if e == 0 else e) - 16383 - 112
    top = m.bit_length() - 1; x = top + q; frac = m - (1 << top)
    digits = ''
    if frac:
        pad = (4 - top % 4) % 4; h = '%0*x' % ((top + pad) // 4, frac << pad); digits = '.' + h.rstrip('0')
    return s + '0x1' + digits + 'p' + ('' if x == 0 else '-' if x < 0 else '+') + str(abs(x))
def whole(hi, lo, how):                  # the bits of x as a whole number
    neg = hi >> 63; e = (hi >> 48) & 0x7fff; f = ((hi & ((1 << 48) - 1)) << 64) | lo
    if e == 0x7fff or (e == 0 and f == 0): return hi, lo
    v = abs(value(hi, lo))
    w = {0: math.floor(v), 1: math.ceil(v) if neg else math.floor(v), 2: math.floor(v) if neg else math.ceil(v),
         3: math.floor(v + Fraction(1, 2))}[how]
    return pack(neg, Fraction(w))
def lit(a): return '(f128){0x%x, 0x%x}' % (a[1], a[0])
def i128(v): return '(((0x%x as u128) << 64) | (0x%x as u128)) as i128' % (v >> 64, v & (2 ** 64 - 1))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['let same(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex); n^ += 1 } }',
     'let text(s:String, want:cstr, what:cstr, n:i64^) { if s != String(want) { println("TEXT ", what, " ", s, " want ", want); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
for name, digits in (('pi', '3.14159265358979323846264338327950288419716939937510'), ('tau', '6.28318530717958647692528676655900576839433879875021'),
                     ('e', '2.71828182845904523536028747135266249775724709369995'), ('ln2', '0.69314718055994530941723212145817656807550013436025'),
                     ('ln10', '2.30258509299404568401799145468436420760110148862877'), ('log2e', '1.44269504088896340735992468100189213742664595415298'),
                     ('log10e', '0.43429448190325182765112891891660508229439700580366'), ('sqrt2', '1.41421356237309504880168872420969807856967187537694')):
    hi, lo = pack(False, dec(digits)[1]); L.append('    same(f128.%s, 0x%x, 0x%x, "%s", &bad)' % (name, hi, lo, name)); count += 1
for k in range(N):
    e = random.choice([random.randint(1, 0x7ffe), random.randint(16383 - 130, 16383 + 130), random.randint(16383 - 3, 16383 + 3), 0, 0, 0x7fff])
    f = random.getrandbits(112) if random.random() < .6 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, 3 << 110, random.getrandbits(20), random.getrandbits(60) << 52, 1 << 100])
    if e == 0x7fff and random.random() < .7: f = 0
    hi = (random.getrandbits(1) << 63) | (e << 48) | (f >> 64); lo = f & (2 ** 64 - 1); x = lit((hi, lo))
    L.append('    text((%s).hex, "%s", "hex %d", &bad)' % (x, hexof(hi, lo), k)); count += 1
    for how, m in ((0, 'trunc'), (1, 'floor'), (2, 'ceil'), (3, 'round')):
        w = whole(hi, lo, how)
        if e == 0x7fff and f: continue
        L.append('    same((%s).%s(), 0x%x, 0x%x, "%s %d", &bad)' % (x, m, w[0], w[1], m, k)); count += 1
    if e != 0x7fff:
        v = abs(value(hi, lo)); sig = 0; ex = 0
        if v:
            mm = f if e == 0 else f | (1 << 112); q = (1 if e == 0 else e) - 16383 - 112; tz = (mm & -mm).bit_length() - 1; sig = mm >> tz; ex = q + tz
        L.append('    if (%s).exponent != %d || (%s).significand != %s { println("PARTS %d"); bad += 1 }' % (x, ex, x, i128(sig), k))
        L.append('    same(f128((%s).sign, (%s).exponent, (%s).significand), 0x%x, 0x%x, "made %d", &bad)' % (x, x, x, hi, lo, k))
        L.append('    same((%s).abs, 0x%x, 0x%x, "abs %d", &bad)' % (x, hi & (2 ** 63 - 1), lo, k)); count += 3
        # of three integers that are not its own: a significand of any size, rounded once
        s2 = random.getrandbits(random.choice([10, 64, 113, 120, 126])) | 1; e2 = random.randint(-16700, 16500); sg = random.choice([1, -1])
        w = pack(sg < 0, Fraction(s2) * Fraction(2) ** e2)
        L.append('    same(f128(%d, %d, %s), 0x%x, 0x%x, "three %d", &bad)' % (sg, e2, i128(s2), w[0], w[1], k)); count += 1
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(L) + '\n')

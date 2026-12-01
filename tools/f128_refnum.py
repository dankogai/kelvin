"""tools/f128_refnum.py SEED N OUT: a Kelvin program that checks f128's conversions to and from numbers against exact Fractions"""
import sys, os, random
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, value
def nearest(v, mant, emin, emax):       # the nearest binary float of mant bits to Fraction v >= 0, as a Fraction; None of an infinity
    if v == 0: return Fraction(0)
    n, d = v.numerator, v.denominator
    e = n.bit_length() - d.bit_length()
    if Fraction(2) ** e > v: e -= 1
    q = max(e - (mant - 1), emin - (mant - 1))
    sc = v / Fraction(2) ** q; m = sc.numerator // sc.denominator; r = sc - m
    if r > Fraction(1, 2) or (r == Fraction(1, 2) and m & 1): m += 1
    w = Fraction(m) * Fraction(2) ** q
    return None if w >= Fraction(2) ** (emax + 1) else w
def lit(v, neg, T):                      # a Kelvin expression of type T of the float of Fraction v, or its infinity
    if v is None: return ('-' if neg else '') + T + '.infinity'
    if v == 0: return '-0.0' if neg else '0.0'
    n, d = v.numerator, v.denominator    # d is a power of 2
    z = (n & -n).bit_length() - 1
    return '%s0x%xp%d' % ('-' if neg else '', n >> z, z - (d.bit_length() - 1))
def u128(v): return '(((0x%x as u128) << 64) | (0x%x as u128))' % (v >> 64, v & (2 ** 64 - 1))
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
L = ['let bits(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) { if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex); n^ += 1 } }',
     'let same64(a:f64, b:f64, what:cstr, n:i64^) { if !(a == b && a.sign == b.sign) { println("F64 ", what, " ", a, " ", b); n^ += 1 } }',
     'let same32(a:f32, b:f32, what:cstr, n:i64^) { if !(a == b && a.sign == b.sign) { println("F32 ", what, " ", a, " ", b); n^ += 1 } }',
     'let main():i32 {', '    var bad:i64 = 0']
count = 0
for k in range(N):
    # an integer of every width to an f128
    w = random.choice([1, 8, 31, 53, 63, 64, 100, 113, 114, 120, 127, 128]); v = random.getrandbits(w) | (random.choice([0, 1]) << (w - 1))
    if random.random() < .2: v = (1 << w) - 1
    hi, lo = pack(False, Fraction(v))
    L.append('    bits(f128(%s), 0x%x, 0x%x, "u128 %d", &bad)' % (u128(v), hi, lo, k)); count += 1
    if v < 2 ** 127:
        hi, lo = pack(True, Fraction(v))
        L.append('    bits(f128(0 - (%s as i128)), 0x%x, 0x%x, "i128 %d", &bad)' % (u128(v), hi | (0 if v else 0), lo, k)) if v else None; count += 1 if v else 0
    if v < 2 ** 64:
        hi, lo = pack(False, Fraction(v)); L.append('    bits(f128(0x%x as u64), 0x%x, 0x%x, "u64 %d", &bad)' % (v, hi, lo, k)); count += 1
    # an f128 of any bits to an f64, an f32 and the integers
    e = random.choice([random.randint(1, 0x7ffe), random.randint(16383 - 70, 16383 + 130), random.randint(16383 - 1080, 16383 - 1020), random.randint(16383 + 1020, 16383 + 1030), random.randint(16383 - 155, 16383 - 120), 0])
    f = random.getrandbits(112) if random.random() < .7 else random.choice([0, 1, (1 << 112) - 1, 1 << 111, (1 << 59) | (1 << 60), 1 << 59, (1 << 59) + 1, (3 << 59), 1 << 88, (1 << 88) + 1, 3 << 88])
    neg = random.random() < .4
    hi = (int(neg) << 63) | (e << 48) | (f >> 64); lo = f & (2 ** 64 - 1)
    x = '(f128){0x%x, 0x%x}' % (lo, hi); v = abs(value(hi, lo))
    L.append('    same64((%s).f64, %s, "f64 %d", &bad)' % (x, lit(nearest(v, 53, -1022, 1023), neg, 'f64'), k))
    L.append('    same32((%s).f32, %s, "f32 %d", &bad)' % (x, lit(nearest(v, 24, -126, 127), neg, 'f32'), k))
    t = v.numerator // v.denominator
    i64 = max(-2 ** 63, -t) if neg else min(2 ** 63 - 1, t); u64 = 0 if neg else min(2 ** 64 - 1, t)
    i128 = max(-2 ** 127, -t) if neg else min(2 ** 127 - 1, t); uu = 0 if neg else min(2 ** 128 - 1, t)
    L.append('    if (%s).i64 != %s { println("I64 %d"); bad += 1 }' % (x, ('i64.min' if i64 == -2 ** 63 else str(i64)), k))
    L.append('    if (%s).u64 != (0x%x as u64) { println("U64 %d"); bad += 1 }' % (x, u64, k))
    L.append('    if (%s).u128 != %s { println("U128 %d"); bad += 1 }' % (x, u128(uu), k))
    L.append('    if (%s).i128 != %s { println("I128 %d"); bad += 1 }' % (x, ('(0 - (%s as i128))' % u128(-i128) if i128 < 0 and i128 != -2 ** 127 else 'i128.min' if i128 < 0 else '(%s as i128)' % u128(i128)), k))
    count += 6
    # an f64 to an f128, exactly
    d = random.choice([random.random() * 10 ** random.randint(-300, 300), float(random.getrandbits(53)), 5e-324 * random.randint(1, 1000), 2.0 ** random.randint(-1074, 1023)])
    hi, lo = pack(neg, Fraction(d)); m, ex = d.hex().split('p')
    L.append('    bits(f128(%s%s), 0x%x, 0x%x, "f64 in %d", &bad)' % ('-' if neg else '', d.hex(), hi, lo, k)); count += 1
L += ['    println(bad, " bad of %d")' % count, '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(l for l in L if l) + '\n')

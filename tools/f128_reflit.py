"""tools/f128_reflit.py SEED N OUT: a Kelvin program that checks number literals where an f128 goes, each read by the
compiler to the f128's bits, against exact Fractions"""
import sys, os, random
from fractions import Fraction
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from f128_ref import pack, dec
random.seed(int(sys.argv[1])); N = int(sys.argv[2])
cases = []                               # (the literal as written, its sign, its magnitude)
for t in ['0.1', '1.0', '0.5', '3.14159265358979323846264338327950288419716939937510', '1e4932', '1.2e4932', '1e-4966', '3e-4966', '6.4e-4966',
          '3.2e-4966', '3.3e-4966', '0.0', '1_000.000_1', '1e1_0', '1.18973149535723176508575932662800702e4932', '1.18973149535723176508575932662800708e4932',
          '3.36210314311209350626267781732175260e-4932', '10384593717069655257060992658440192.0', '10384593717069655257060992658440193.0',
          '5192296858534827628530496329220097.0', '0.0001', '123456789012345678901234567890123456789.0', '1e113', '1E5', '1e+5', '2.5e-3']:
    cases.append((t, False, dec(t.replace('_', ''))[1]))
for _ in range(N):
    nd = random.choice([1, 2, 5, 17, 30, 36, 37, 40, 60]); ds = ''.join(random.choice('0123456789') for _ in range(nd))
    pt = random.randint(0, nd); e = random.choice([0, 0, 0, random.randint(-40, 40), random.randint(-5000, 5000), random.randint(-4975, -4925), random.randint(4900, 4940)])
    t = (ds[:pt] or '0') + '.' + (ds[pt:] or '0') + ('e%d' % e if e else '')
    cases.append((t, random.random() < .3, dec(t)[1]))
for _ in range(N // 3):
    nh = random.choice([1, 3, 14, 28, 29, 30, 31, 40]); hs = ''.join(random.choice('0123456789abcdefABCDEF') for _ in range(nh)); pt = random.randint(0, nh)
    e = random.choice([0, random.randint(-200, 200), random.randint(-16600, 16500)]); ip, fp = hs[:pt] or '0', hs[pt:] or '0'
    cases.append(('0x%s.%sp%d' % (ip, fp, e), random.random() < .3, Fraction(int(ip + fp, 16)) * Fraction(2) ** (e - 4 * len(fp))))
for t in ['0', '7', '18446744073709551615', '9007199254740993', '0xffffffffffffffff', '0b101', '017', '1_000_000']:
    cases.append((t, False, Fraction(int(t.replace('_', ''), 8 if t.startswith('0') and t[1:].isdigit() and len(t) > 1 else 0))))
out = ['let check(x:f128, hi:u64, lo:u64, what:cstr, n:i64^) {',
       '    if x.hi != hi || x.lo != lo { println("BITS ", what, " ", x.hi.hex, " ", x.lo.hex); n^ += 1 }', '}',
       'let main():i32 {', '    var bad:i64 = 0']
for t, neg, v in cases:
    hi, lo = pack(neg, v)
    out.append('    check(%s%s, 0x%x, 0x%x, "%s%s", &bad)' % ('-' if neg else '', t, hi, lo, '-' if neg else '', t))
out += ['    println(bad, " bad of %d")' % len(cases), '    return 0', '}']
open(sys.argv[3], 'w').write('\n'.join(out) + '\n')

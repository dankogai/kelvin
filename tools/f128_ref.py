"""tools/f128_ref.py SEED N OUT: a Kelvin program that checks f128(text) and its text; an exact reference of binary128 by Fractions: text -> bits, bits -> text (Kelvin's rule), and the checks"""
from fractions import Fraction
import random
EMIN, BIAS = -16382, 16383
def pack(neg, v):                       # v: a Fraction > 0; the nearest binary128, ties to even -> (hi, lo)
    s = 1 << 63 if neg else 0
    if v == 0: return s, 0
    n, d = v.numerator, v.denominator
    e = n.bit_length() - d.bit_length()          # 2^(e-1) < v < 2^(e+1)
    if Fraction(1 << e if e >= 0 else 1, 1 if e >= 0 else 1 << -e) > v: e -= 1   # now 2^e <= v < 2^(e+1)
    q = max(e - 112, -16494)
    scaled = v / (Fraction(2) ** q)
    m = scaled.numerator // scaled.denominator
    r = scaled - m
    if r > Fraction(1, 2) or (r == Fraction(1, 2) and m & 1): m += 1
    if m == 1 << 113: m >>= 1; q += 1
    if m == 0: return s, 0
    if m < 1 << 112: bits = m
    else:
        be = q + 112 + BIAS
        if be >= 32767: return s | (0x7fff << 48), 0
        bits = (m & ((1 << 112) - 1)) | (be << 112)
    return s | (bits >> 64), bits & ((1 << 64) - 1)
def value(hi, lo):                      # a finite one's Fraction, with its sign
    neg = hi >> 63; e = (hi >> 48) & 0x7fff; f = ((hi & ((1 << 48) - 1)) << 64) | lo
    m = f if e == 0 else f | (1 << 112); q = (1 if e == 0 else e) - BIAS - 112
    return (-1 if neg else 1) * Fraction(m) * Fraction(2) ** q
def text(hi, lo):
    neg = hi >> 63; e = (hi >> 48) & 0x7fff; f = ((hi & ((1 << 48) - 1)) << 64) | lo
    if e == 0x7fff: return 'nan' if f else ('-inf' if neg else 'inf')
    v = abs(value(hi, lo))
    if v == 0: return '-0.0' if neg else '0.0'
    x = len(str(v.numerator)) - len(str(v.denominator))
    while Fraction(10) ** x > v: x -= 1
    while Fraction(10) ** (x + 1) <= v: x += 1
    while True:
        sc = v / Fraction(10) ** (x - 35); d = sc.numerator // sc.denominator; r = sc - d
        if r > Fraction(1, 2) or (r == Fraction(1, 2) and d & 1): d += 1
        if d >= 10 ** 36: x += 1; continue
        break
    ds = str(d).rstrip('0') or '0'; n = len(ds); s = '-' if neg else ''
    if not (v <= Fraction(2) ** 113 and x >= -4):
        return s + ds[0] + ('.' + ds[1:] if n > 1 else '') + 'e' + ('-' if x < 0 else '+') + ('%02d' % abs(x))
    if x < 0: return s + '0.' + '0' * (-x - 1) + ds
    ip = (ds + '0' * (x + 1))[:x + 1]; fp = ds[x + 1:] or '0'
    return s + ip + '.' + fp
def dec(t):                              # a decimal's Fraction
    t = t.strip(); neg = t.startswith('-'); t = t.lstrip('+-')
    m, _, e = t.lower().partition('e'); e = int(e) if e else 0
    ip, _, fp = m.partition('.')
    return neg, Fraction(int(ip + fp or '0'), 1) * Fraction(10) ** (e - len(fp))
if __name__ == '__main__':
    import sys
    random.seed(int(sys.argv[1])); N = int(sys.argv[2])
    cases = ['0.1', '1', '-0.5', '3.14159265358979323846264338327950288419716939937510', '1e4932', '1.2e4932', '1e-4966', '3e-4966', '6.4e-4966', '3.2e-4966', '3.3e-4966',
             '1.18973149535723176508575932662800702e4932', '1.18973149535723176508575932662800708e4932', '3.36210314311209350626267781732175260e-4932', '10384593717069655257060992658440192', '10384593717069655257060992658440193',
             '5192296858534827628530496329220097', '0.0001', '0.00001', '123456789012345678901234567890123456789', '9007199254740993', '1e113', '1e34', '1e35', '-1e-7']
    for _ in range(N):
        nd = random.choice([1, 2, 5, 17, 30, 36, 37, 40, 60]); ds = ''.join(random.choice('0123456789') for _ in range(nd))
        pt = random.randint(0, nd); e = random.choice([0, 0, 0, random.randint(-40, 40), random.randint(-5000, 5000), random.randint(-4975, -4925), random.randint(4900, 4940)])
        cases.append(('-' if random.random() < .3 else '') + ds[:pt] + '.' + ds[pt:] + ('e%d' % e if e else ''))
    out = ['let check(t:cstr, hi:u64, lo:u64, want:cstr, n:i64^) {', '    let x = f128(t)', '    let s:String = x.string',
           '    let back = f128(s.cstr)', '    if x.hi != hi || x.lo != lo { println("BITS ", t, " ", x.hi.hex, " ", x.lo.hex); n^ += 1 }',
           '    if s != String(want) { println("TEXT ", t, " ", s, " want ", want); n^ += 1 }',
           '    if back.hi != x.hi || back.lo != x.lo { println("BACK ", t, " ", s); n^ += 1 }', '}', 'let main():i32 {', '    var bad:i64 = 0']
    for t in cases:
        neg, v = dec(t); hi, lo = pack(neg, v)
        out.append('    check("%s", 0x%x, 0x%x, "%s", &bad)' % (t, hi, lo, text(hi, lo)))
    out += ['    println(bad, " bad of %d")' % len(cases), '    return 0', '}']
    open(sys.argv[3], 'w').write('\n'.join(out) + '\n')

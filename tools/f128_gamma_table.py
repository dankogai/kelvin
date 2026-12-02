"""tools/f128_gamma_table.py: modules/f128.k's tables of lgamma and tgamma (#841), each number to 256 bits, cut: the
coefficients of Stirling's series, B(2k) / (2k(2k - 1)) for k from 1 to 34, with their signs; zeta(k) for k from 2 to
47, of the series of lgamma(1 + t); Euler's gamma, log(pi) and log(2 pi) / 2. It needs mpmath"""
import mpmath
mpmath.mp.prec = 1200
def bits(v):                             # (sign, e, four words) of v, cut to 256 bits
    neg = v < 0; v = abs(v)
    k = int(mpmath.floor(mpmath.log(v, 2))); M = int(mpmath.floor(v * mpmath.mpf(2) ** (255 - k)))
    if M >> 256: M >>= 1; k += 1
    if not M >> 255: M <<= 1; k -= 1
    return neg, k - 255, ['0x%016X' % ((M >> (64 * (3 - i))) & (2 ** 64 - 1)) for i in range(4)]
def table(name, what, vals, first):
    ws, es, ns = [], [], []
    for v in vals:
        n, e, w = bits(v); ws += w; es.append(str(e)); ns.append('true' if n else 'false')
    n = len(vals)
    print('// %s, of k from %d to %d; written by tools/f128_gamma_table.py' % (what, first, first + n - 1))
    print('let %s(k:i64):f128_w {' % name)
    print('    let w:[u64](%d) = [' % (4 * n))
    print(',\n'.join('        ' + ', '.join(ws[i:i + 4]) for i in range(0, len(ws), 4)))
    print('    ]')
    print('    let e:[i64](%d) = [%s]' % (n, ', '.join(es)))
    if any(x == 'true' for x in ns): print('    let neg:[bool](%d) = [%s]' % (n, ', '.join(ns)))
    print('    let i:i64 = k - %d' % first)
    print('    return (f128_w){%s, e[i], ((w[4 * i] as u128) << 64) | (w[4 * i + 1] as u128), ((w[4 * i + 2] as u128) << 64) | (w[4 * i + 3] as u128)}' % ('neg[i]' if any(x == 'true' for x in ns) else 'false'))
    print('}')
table('f128_w_stirling', "Stirling's coefficients, B(2k) / (2k(2k - 1))", [mpmath.bernoulli(2 * k) / (2 * k * (2 * k - 1)) for k in range(1, 35)], 1)
print()
table('f128_w_zeta', 'zeta(k)', [mpmath.zeta(k) for k in range(2, 48)], 2)
print()
for name, v in (('f128_w_euler', mpmath.euler), ('f128_w_log_pi', mpmath.log(mpmath.pi)), ('f128_w_log_root_two_pi', mpmath.log(2 * mpmath.pi) / 2)):
    n, e, w = bits(v)
    print('let %s():f128_w { f128_w_bits(%d, %s) }' % (name, e, ', '.join(w)))

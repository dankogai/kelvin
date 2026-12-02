"""tools/f128_two_over_pi.py: the bits of 2/pi after the point, 264 words of 64, the first the top, as modules/f128.k's
f128_w_two_over_pi has them. With the word nearest: how near a whole quarter turn an f128 of a half and more comes,
x * 2/pi to a whole number, by the continued fraction of 2^E * 2/pi of each exponent E: the least |q * a - p| of a
q below 2^113 is that of the last convergent below it. It needs mpmath"""
import sys, mpmath
N = 264
if len(sys.argv) < 2:
    mpmath.mp.prec = 64 * N + 200
    v = int(mpmath.floor(2 / mpmath.pi * mpmath.mpf(2) ** (64 * N)))
    ws = [(v >> (64 * (N - 1 - i))) & (2 ** 64 - 1) for i in range(N)]
    print(',\n'.join('        ' + ', '.join('0x%016X' % w for w in ws[i:i + 4]) for i in range(0, N, 4)))
else:
    mpmath.mp.prec = 64 * N + 600
    TB = 64 * N + 512; P = 600
    T = int(mpmath.floor(2 / mpmath.pi * mpmath.mpf(2) ** TB))
    worst = (0, None)
    for E in range(-113, 16272):         # x = M * 2^E, M of 113 bits
        sh = TB - E - P
        n = (T >> sh) & ((1 << P) - 1) if E >= 0 else T >> sh              # the fraction of 2^E * 2/pi, n / 2^P
        a, b = n, 1 << P
        p0, q0, p1, q1 = 0, 1, 1, 0
        best = None
        while b:
            t = a // b
            p0, q0, p1, q1 = p1, q1, t * p1 + p0, t * q1 + q0
            a, b = b, a - t * b
            if q1 >= 1 << 113: break
            best = (p1, q1)
        dist = abs(best[1] * n - (best[0] << P))
        z = P - dist.bit_length()        # dist / 2^P is 2^-(z + 1) and more
        if z > worst[0]: worst = (z, E)
    print('never within 2^-%d of a whole quarter turn; the nearest at E = %d' % (worst[0] + 1, worst[1]))

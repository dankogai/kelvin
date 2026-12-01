/* f128lit.c - a number literal's value as an f128's bits (#813): IEEE 754's
   binary128, the nearest to the literal's digits, a tie to the even one,
   as modules/f128.k's f128(text) reads them. kelvinc is C and has no
   BigInt, so the digits are reckoned in integers of 32-bit limbs here:
   the literal over a power of 10, divided once, 117 bits of quotient and
   whether a remainder is left. */
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t *d; /* little-endian limbs */
    int n, cap;
} Big;

static void big_room(Big *b, int n) {
    if (n <= b->cap)
        return;
    b->cap = n * 2 + 8;
    b->d = realloc(b->d, sizeof(uint32_t) * (size_t)b->cap);
    if (!b->d)
        abort();
}

static void big_trim(Big *b) {
    while (b->n > 0 && b->d[b->n - 1] == 0)
        b->n--;
}

/* b = b * m + a */
static void big_muladd(Big *b, uint32_t m, uint32_t a) {
    uint64_t carry = a;
    for (int i = 0; i < b->n; i++) {
        uint64_t v = (uint64_t)b->d[i] * m + carry;
        b->d[i] = (uint32_t)v;
        carry = v >> 32;
    }
    if (carry) {
        big_room(b, b->n + 1);
        b->d[b->n++] = (uint32_t)carry;
    }
}

static int big_bits(const Big *b) {
    if (b->n == 0)
        return 0;
    uint32_t top = b->d[b->n - 1];
    int k = 0;
    while (top) {
        k++;
        top >>= 1;
    }
    return (b->n - 1) * 32 + k;
}

static void big_shl(Big *b, int bits) {
    if (b->n == 0 || bits <= 0)
        return;
    int limbs = bits / 32, rest = bits % 32, n = b->n;
    big_room(b, n + limbs + 1);
    for (int i = n + limbs; i >= 0; i--) { /* the new limb i, of the old ones i - limbs and the one below it */
        int src = i - limbs;
        uint64_t v = 0;
        if (src >= 0 && src < n)
            v |= (uint64_t)b->d[src] << rest;
        if (rest && src - 1 >= 0 && src - 1 < n)
            v |= (uint64_t)b->d[src - 1] >> (32 - rest);
        b->d[i] = (uint32_t)v;
    }
    b->n = n + limbs + 1;
    big_trim(b);
}

static void big_shr1(Big *b) {
    uint32_t carry = 0;
    for (int i = b->n - 1; i >= 0; i--) {
        uint32_t v = b->d[i];
        b->d[i] = (v >> 1) | (carry << 31);
        carry = v & 1;
    }
    big_trim(b);
}

static int big_cmp(const Big *a, const Big *b) {
    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i])
            return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

/* a -= b, where a >= b */
static void big_sub(Big *a, const Big *b) {
    int64_t borrow = 0;
    for (int i = 0; i < a->n; i++) {
        int64_t v = (int64_t)a->d[i] - (i < b->n ? b->d[i] : 0) - borrow;
        borrow = v < 0;
        a->d[i] = (uint32_t)(v + (borrow ? ((int64_t)1 << 32) : 0));
    }
    big_trim(a);
}

/* 128 bits as two halves */
typedef struct {
    uint64_t hi, lo;
} U128;

static int u128_top(U128 v) { /* the place of its top bit that is set, -1 of 0 */
    for (int i = 127; i >= 0; i--)
        if ((i >= 64 ? v.hi >> (i - 64) : v.lo >> i) & 1)
            return i;
    return -1;
}

static U128 u128_shl(U128 v, int n) {
    if (n <= 0)
        return v;
    if (n >= 128)
        return (U128){0, 0};
    if (n >= 64)
        return (U128){v.lo << (n - 64), 0};
    return (U128){(v.hi << n) | (v.lo >> (64 - n)), v.lo << n};
}

static U128 u128_shr(U128 v, int n) {
    if (n <= 0)
        return v;
    if (n >= 128)
        return (U128){0, 0};
    if (n >= 64)
        return (U128){0, v.hi >> (n - 64)};
    return (U128){v.hi >> n, (v.lo >> n) | (v.hi << (64 - n))};
}

static int u128_cmp(U128 a, U128 b) {
    if (a.hi != b.hi)
        return a.hi < b.hi ? -1 : 1;
    return a.lo == b.lo ? 0 : a.lo < b.lo ? -1 : 1;
}

/* the f128 nearest sig * 2^exp, negated where neg, a tie to the even one,
   sticky whether bits below sig were lost: modules/f128.k's f128_pack */
static void f128_pack(bool neg, long exp, U128 sig, bool sticky, uint64_t *hi, uint64_t *lo) {
    uint64_t s = neg ? (uint64_t)1 << 63 : 0;
    *hi = s, *lo = 0;
    int top = u128_top(sig);
    if (top < 0)
        return;
    long e = top + exp, q = e - 112;
    if (q < -16494)
        q = -16494;
    long shift = q - exp;
    U128 m = {0, 0};
    if (shift <= 0) {
        m = u128_shl(sig, (int)-shift);
    } else if (shift <= 128) {
        m = u128_shr(sig, (int)shift); /* 0 where every bit is dropped */
        U128 half = u128_shl((U128){0, 1}, (int)shift - 1);
        U128 kept = u128_shl(m, (int)shift);
        U128 rest = {sig.hi - kept.hi - (sig.lo < kept.lo), sig.lo - kept.lo}; /* the bits dropped */
        int c = u128_cmp(rest, half);
        if (c > 0 || (c == 0 && (sticky || (m.lo & 1)))) {
            m.lo++;
            if (m.lo == 0)
                m.hi++;
        }
    }
    if (m.hi == ((uint64_t)1 << 49) && m.lo == 0) { /* rounded up to the next power of 2 */
        m = u128_shr(m, 1);
        q++;
    }
    if (m.hi == 0 && m.lo == 0)
        return;
    if (m.hi < ((uint64_t)1 << 48)) { /* a subnormal */
        *hi = s | m.hi, *lo = m.lo;
        return;
    }
    long be = q + 112 + 16383;
    if (be >= 32767) { /* an infinity */
        *hi = s | ((uint64_t)0x7fff << 48);
        return;
    }
    *hi = s | ((uint64_t)be << 48) | (m.hi & (((uint64_t)1 << 48) - 1));
    *lo = m.lo;
}

static U128 big_low(const Big *b) { /* its low 128 bits */
    U128 v = {0, 0};
    for (int i = 0; i < 4 && i < b->n; i++) {
        if (i < 2)
            v.lo |= (uint64_t)b->d[i] << (32 * i);
        else
            v.hi |= (uint64_t)b->d[i] << (32 * (i - 2));
    }
    return v;
}

static int hex_value(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    c |= 32;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : 99;
}

/* The bits of the f128 nearest the number literal text, negated where
   neg: a decimal, with a point and an exponent or neither, an integer in
   any of the bases a literal is written in, a hex float, 0x1.8p1, and inf
   and nan. A _ among the digits is passed over. false where text is no
   such literal */
bool f128_literal(const char *text, bool neg, uint64_t *hi, uint64_t *lo) {
    uint64_t s = neg ? (uint64_t)1 << 63 : 0;
    *hi = s, *lo = 0;
    if (!strcmp(text, "nan")) {
        *hi = (uint64_t)0x7fff8 << 44;
        return true;
    }
    if (!strcmp(text, "inf")) {
        *hi = s | ((uint64_t)0x7fff << 48);
        return true;
    }
    const char *p = text;
    Big num = {0}, den = {0};
    bool seen = false;
    if (p[0] == '0' && (p[1] | 32) == 'x') { /* hex digits, a point, a p and its power of 2 */
        long e2 = 0;
        for (p += 2; hex_value(*p) < 16 || *p == '_'; p++)
            if (*p != '_')
                big_muladd(&num, 16, (uint32_t)hex_value(*p)), seen = true;
        if (*p == '.')
            for (p++; hex_value(*p) < 16 || *p == '_'; p++)
                if (*p != '_')
                    big_muladd(&num, 16, (uint32_t)hex_value(*p)), e2 -= 4, seen = true;
        if ((*p | 32) == 'p') {
            char *end;
            long x = strtol(p + 1, &end, 10);
            if (end == p + 1)
                seen = false;
            e2 += x < -100000 ? -100000 : x > 100000 ? 100000 : x;
            p = end;
        }
        if (!seen || *p) {
            free(num.d);
            return false;
        }
        bool sticky = false;
        int bl = big_bits(&num);
        if (bl > 120) { /* the top 120 bits, and whether the rest were set */
            int sh = bl - 120;
            for (int i = 0; i < sh && !sticky; i++)
                sticky = (num.d[i / 32] >> (i % 32)) & 1;
            for (int i = 0; i < sh; i++)
                big_shr1(&num);
            e2 += sh;
        }
        f128_pack(neg, e2, big_low(&num), sticky, hi, lo);
        free(num.d);
        return true;
    }
    if (p[0] == '0' && ((p[1] | 32) == 'b' || (p[1] | 32) == 'o')) { /* an integer in base 2 or 8 */
        uint32_t base = (p[1] | 32) == 'b' ? 2 : 8;
        for (p += 2; *p; p++) {
            if (*p == '_')
                continue;
            if (*p < '0' || (uint32_t)(*p - '0') >= base) {
                free(num.d);
                return false;
            }
            big_muladd(&num, base, (uint32_t)(*p - '0'));
            seen = true;
        }
        if (seen) {
            bool sticky = false;
            int bl = big_bits(&num);
            long e2 = 0;
            if (bl > 120) {
                int sh = bl - 120;
                for (int i = 0; i < sh && !sticky; i++)
                    sticky = (num.d[i / 32] >> (i % 32)) & 1;
                for (int i = 0; i < sh; i++)
                    big_shr1(&num);
                e2 = sh;
            }
            f128_pack(neg, e2, big_low(&num), sticky, hi, lo);
        }
        free(num.d);
        return seen;
    }
    if (p[0] == '0' && p[1] && !strpbrk(p, ".eE89")) { /* 017: C's octal, as kelvinc hands an integer's digits to C */
        for (p++; *p; p++) {
            if (*p == '_')
                continue;
            if (*p < '0' || *p > '7') {
                free(num.d);
                return false;
            }
            big_muladd(&num, 8, (uint32_t)(*p - '0'));
        }
        bool sticky = false;
        int bl = big_bits(&num);
        long e2 = 0;
        if (bl > 120) {
            int sh = bl - 120;
            for (int i = 0; i < sh && !sticky; i++)
                sticky = (num.d[i / 32] >> (i % 32)) & 1;
            for (int i = 0; i < sh; i++)
                big_shr1(&num);
            e2 = sh;
        }
        f128_pack(neg, e2, big_low(&num), sticky, hi, lo);
        free(num.d);
        return true;
    }
    long e10 = 0, nd = 0;
    for (; (*p >= '0' && *p <= '9') || *p == '_'; p++) {
        if (*p == '_')
            continue;
        big_muladd(&num, 10, (uint32_t)(*p - '0'));
        if (nd > 0 || *p != '0')
            nd++;
        seen = true;
    }
    if (*p == '.')
        for (p++; (*p >= '0' && *p <= '9') || *p == '_'; p++) {
            if (*p == '_')
                continue;
            big_muladd(&num, 10, (uint32_t)(*p - '0'));
            if (nd > 0 || *p != '0')
                nd++;
            e10--;
            seen = true;
        }
    if (seen && (*p | 32) == 'e') {
        const char *x = p + 1;
        bool xneg = *x == '-';
        if (*x == '-' || *x == '+')
            x++;
        long v = 0;
        bool any = false;
        for (; (*x >= '0' && *x <= '9') || *x == '_'; x++) {
            if (*x == '_')
                continue;
            if (v < 1000000)
                v = v * 10 + (*x - '0');
            any = true;
        }
        if (!any)
            seen = false;
        e10 += xneg ? -v : v;
        p = x;
    }
    if (!seen || *p) {
        free(num.d);
        return false;
    }
    if (num.n == 0) { /* 0 */
        free(num.d);
        return true;
    }
    if (nd + e10 > 4940) { /* past the greatest, about 1.19e4932 */
        *hi = s | ((uint64_t)0x7fff << 48);
        free(num.d);
        return true;
    }
    if (nd + e10 < -4970) { /* less than half the least, about 6.5e-4966: 0 */
        free(num.d);
        return true;
    }
    big_muladd(&den, 0, 1);
    for (long i = 0; i < e10; i++)
        big_muladd(&num, 10, 0);
    for (long i = 0; i < -e10; i++)
        big_muladd(&den, 10, 0);
    /* a quotient of 116 bits or 117, and whether a remainder is left */
    long sh = 116 - (big_bits(&num) - big_bits(&den));
    if (sh >= 0)
        big_shl(&num, (int)sh);
    else
        big_shl(&den, (int)-sh);
    U128 q = {0, 0};
    big_shl(&den, 116);
    for (int bit = 116; bit >= 0; bit--) {
        if (big_cmp(&num, &den) >= 0) {
            big_sub(&num, &den);
            if (bit >= 64)
                q.hi |= (uint64_t)1 << (bit - 64);
            else
                q.lo |= (uint64_t)1 << bit;
        }
        big_shr1(&den);
    }
    f128_pack(neg, -sh, q, num.n != 0, hi, lo);
    free(num.d);
    free(den.d);
    return true;
}

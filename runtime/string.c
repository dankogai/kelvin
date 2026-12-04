/* string.c - the text of values: x.cstr (#22), and x.dec, x.hex, x.oct
   and x.bin (#21)

   Every function writes into a buffer on the caller's stack, which
   kelvinc sizes for the longest text the value can have, and returns it
   as u8^. Nothing is allocated. */
#include "kelvin_prelude.h"

#include <complex.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned __int128 umax;

/* digits of v in base 2, 8, 10 or 16 into out (at least 132 bytes) */
static void digits(umax v, int base, bool upper, char *out) {
    const char *set = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    char buf[132];
    char *p = buf + sizeof buf;
    *--p = '\0';
    do {
        *--p = set[(int)(v % (unsigned)base)];
        v /= (unsigned)base;
    } while (v);
    strcpy(out, p);
}

/* ---------- x.cstr (#22) ---------- */

static uint8_t *put(uint8_t *buf, const char *text) {
    strcpy((char *)buf, text);
    return buf;
}

uint8_t *kv_cstr_bool(bool v, uint8_t *buf) { return put(buf, v ? "true" : "false"); }

uint8_t *kv_cstr_char(char v, uint8_t *buf) {
    buf[0] = (uint8_t)v;
    buf[1] = '\0';
    return buf;
}

uint8_t *kv_cstr_i64(long long v, uint8_t *buf) {
    snprintf((char *)buf, KV_CSTR_SCALAR, "%lld", v);
    return buf;
}

uint8_t *kv_cstr_u64(unsigned long long v, uint8_t *buf) {
    snprintf((char *)buf, KV_CSTR_SCALAR, "%llu", v);
    return buf;
}

/* as print shows it (#258): every digit, with a point, "1.0" and
   "0.10000000000000001" (#259), so that the text of an Array, a struct
   or an Optional pastes back into Kelvin as the value; a NaN has no
   meaningful sign and is "nan" */
uint8_t *kv_cstr_f32(float v, uint8_t *buf) {
    char t[96];
    snprintf((char *)buf, KV_CSTR_SCALAR, "%s", kv_f32_text(v, t));
    return buf;
}

uint8_t *kv_cstr_f64(double v, uint8_t *buf) {
    char t[96];
    snprintf((char *)buf, KV_CSTR_SCALAR, "%s", kv_f64_text(v, t));
    return buf;
}

uint8_t *kv_cstr_f80(long double v, uint8_t *buf) {
    char t[96];
    snprintf((char *)buf, KV_CSTR_SCALAR, "%s", kv_f80_text(v, t));
    return buf;
}

/* re+imi; buf already holds re */
static uint8_t *complex_text(uint8_t *buf, const uint8_t *im) {
    if (im[0] != '-')
        strcat((char *)buf, "+");
    strcat((char *)buf, (const char *)im);
    strcat((char *)buf, "i");
    return buf;
}

uint8_t *kv_cstr_cf(float _Complex v, uint8_t *buf) {
    uint8_t im[KV_CSTR_SCALAR];
    return complex_text(kv_cstr_f32(crealf(v), buf), kv_cstr_f32(cimagf(v), im));
}

uint8_t *kv_cstr_cd(double _Complex v, uint8_t *buf) {
    uint8_t im[KV_CSTR_SCALAR];
    return complex_text(kv_cstr_f64(creal(v), buf), kv_cstr_f64(cimag(v), im));
}

uint8_t *kv_cstr_cld(long double _Complex v, uint8_t *buf) {
    uint8_t im[KV_CSTR_SCALAR];
    return complex_text(kv_cstr_f80(creall(v), buf), kv_cstr_f80(cimagl(v), im));
}

/* a string is its own text; kv_cstr_cstr keeps a const string const */
uint8_t *kv_cstr_str(const char *v, uint8_t *buf) { return v ? (uint8_t *)v : put(buf, "nowhere"); } /* (#260) */

const uint8_t *kv_cstr_cstr(const char *v, uint8_t *buf) { return kv_cstr_str(v, buf); }

/* an address as 0x and its digits; a null pointer is nowhere, as Kelvin
   writes it (#260): 0x0 would read back as 0, an i64 */
uint8_t *kv_cstr_ptr(const volatile void *v, uint8_t *buf) {
    if (!v)
        return put(buf, "nowhere");
    char hex[132];
    digits((uintptr_t)v, 16, false, hex);
    strcpy((char *)buf, "0x");
    strcat((char *)buf, hex);
    return buf;
}

uint8_t *kv_cstr_u128(unsigned __int128 v, uint8_t *buf) {
    char text[132];
    digits(v, 10, false, text);
    return put(buf, text);
}

uint8_t *kv_cstr_i128(__int128 v, uint8_t *buf) {
    char text[132];
    /* negate as unsigned so that the minimum value works too */
    digits(v < 0 ? (umax)0 - (umax)v : (umax)v, 10, false, text);
    strcpy((char *)buf, v < 0 ? "-" : "");
    strcat((char *)buf, text);
    return buf;
}

/* ---------- the derived text of structs ---------- */

uint8_t *kv_cstr_end(uint8_t *s) { return s + strlen((char *)s); }

uint8_t *kv_cstr_put(uint8_t *p, const char *text) {
    size_t n = strlen(text);
    memcpy(p, text, n + 1);
    return p + n;
}

/* the text in s, up to its NUL or `limit` bytes; more than KV_CSTR_STR
   bytes are cut and end in "..." */
static uint8_t *put_chars(uint8_t *p, const char *s, size_t limit) {
    size_t n = 0;
    while (n < limit && n <= KV_CSTR_STR && s[n])
        n++;
    if (n > KV_CSTR_STR) {
        memcpy(p, s, KV_CSTR_STR - 3);
        return kv_cstr_put(p + KV_CSTR_STR - 3, "...");
    }
    memcpy(p, s, n);
    p[n] = '\0';
    return p + n;
}

/* ---------- text inside a value, quoted (#123) ---------- */

/* the escape of byte c in quoted text, into e; its length */
static size_t quote_escape(uint8_t c, bool bytes, char e[8]) {
    switch (c) {
    case '"': return (size_t)snprintf(e, 8, "\\\"");
    case '\\': return (size_t)snprintf(e, 8, "\\\\");
    case '\n': return (size_t)snprintf(e, 8, "\\n");
    case '\r': return (size_t)snprintf(e, 8, "\\r");
    case '\t': return (size_t)snprintf(e, 8, "\\t");
    default: break;
    }
    if (c < 0x20 || c == 0x7F)
        return (size_t)snprintf(e, 8, bytes ? "\\x%02x" : "\\u%04x", c);
    if (bytes && c >= 0x80)
        return (size_t)snprintf(e, 8, "\\x%02x", c);
    e[0] = (char)c;
    e[1] = 0;
    return 1;
}

/* "at", escaped, in at most room bytes and a NUL; cut with ..." where the
   whole does not fit, never inside a codepoint of text */
static uint8_t *quoted_into(const uint8_t *at, size_t n, size_t room, bool bytes, uint8_t *p) {
    char e[8];
    size_t whole = 2;
    for (size_t i = 0; i < n; i++)
        whole += quote_escape(at[i], bytes, e);
    size_t used = 0;
    p[used++] = '"';
    for (size_t i = 0; i < n; i++) {
        size_t k = quote_escape(at[i], bytes, e);
        if (whole > room) {
            bool starts = bytes || (at[i] & 0xC0) != 0x80;
            if (starts && used + k + 4 > room)
                break;
        }
        memcpy(p + used, e, k);
        used += k;
        if (whole > room && i + 1 < n && used + 4 > room)
            break;
    }
    if (whole > room) {
        while (!bytes && used > 1 && (p[used - 1] & 0xC0) == 0x80) /* not inside a codepoint */
            used--;
        if (!bytes && used > 1 && p[used - 1] >= 0xC0)
            used--;
        memcpy(p + used, "...", 3);
        used += 3;
    }
    p[used++] = '"';
    p[used] = 0;
    return p + used;
}

uint8_t *kv_cstr_quoted_string(kv_string s, uint8_t *p) {
    return quoted_into(s.b.at ? s.b.at : (const uint8_t *)"", s.b.count, KV_CSTR_SCALAR - 1, false, p);
}

uint8_t *kv_cstr_quoted_bytes(kv_bytes b, uint8_t *p) {
    return quoted_into(b.at ? b.at : (const uint8_t *)"", b.count, KV_CSTR_SCALAR - 1, true, p);
}

uint8_t *kv_cstr_quoted_str(const char *s, uint8_t *p) {
    if (!s)
        return kv_cstr_put(p, "nowhere"); /* as Kelvin writes it (#259) */
    return quoted_into((const uint8_t *)s, strlen(s), KV_CSTR_STR, false, p);
}

/* text of a type only C sees inside a value (#259), as xmlChar^: quoted,
   as a cstr's, so that it pastes back */
uint8_t *kv_cstr_quoted_text(uint8_t *p, const void *s) { return kv_cstr_quoted_str((const char *)s, p); }

uint8_t *kv_cstr_put_str(uint8_t *p, const char *s) { return s ? put_chars(p, s, SIZE_MAX) : kv_cstr_put(p, "nowhere"); } /* (#260) */

uint8_t *kv_cstr_put_text(uint8_t *p, const void *s) { return kv_cstr_put_str(p, (const char *)s); }

uint8_t *kv_cstr_put_address(uint8_t *p, const volatile void *v) { return kv_cstr_end(kv_cstr_ptr(v, p)); }

/* ---------- properties: .dec, .hex, .oct, .bin (#21) ---------- */

/* sign (signed types always have one), prefix, digits */
static uint8_t *number_text(bool is_signed, bool neg, umax mag, int base, uint8_t *buf) {
    const char *prefix = base == 16 ? "0x" : base == 8 ? "0o" : base == 2 ? "0b" : "";
    char num[132], text[140] = "";
    digits(mag, base, false, num);
    strcat(text, is_signed ? (neg ? "-" : "+") : "");
    strcat(text, prefix);
    strcat(text, num);
    strcpy((char *)buf, text); /* kelvinc sizes buf for the longest text */
    return buf;
}

/* the magnitude of v without overflowing on the minimum value */
static umax magnitude(long long v) { return v < 0 ? (umax)(-(v + 1)) + 1 : (umax)v; }

#define KV_INT_PROPERTIES(name, base) \
    uint8_t *kv_##name##_signed(long long v, uint8_t *buf) { \
        return number_text(true, v < 0, magnitude(v), base, buf); \
    } \
    uint8_t *kv_##name##_unsigned(unsigned long long v, uint8_t *buf) { \
        return number_text(false, false, v, base, buf); \
    } \
    uint8_t *kv_##name##_char(char v, uint8_t *buf) { /* C's char may be either */ \
        return CHAR_MIN < 0 ? kv_##name##_signed(v, buf) : kv_##name##_unsigned((unsigned char)v, buf); \
    }
KV_INT_PROPERTIES(dec, 10)
KV_INT_PROPERTIES(hex, 16)
KV_INT_PROPERTIES(oct, 8)
KV_INT_PROPERTIES(bin, 2)

#define KV_INT128_PROPERTIES(name, base) \
    uint8_t *kv_##name##_i128(__int128 v, uint8_t *buf) { \
        return number_text(true, v < 0, v < 0 ? (umax)0 - (umax)v : (umax)v, base, buf); \
    } \
    uint8_t *kv_##name##_u128(unsigned __int128 v, uint8_t *buf) { \
        return number_text(false, false, v, base, buf); \
    }
KV_INT128_PROPERTIES(dec, 10)
KV_INT128_PROPERTIES(hex, 16)
KV_INT128_PROPERTIES(oct, 8)
KV_INT128_PROPERTIES(bin, 2)

/* floats: always signed; a NaN has no meaningful sign and is "nan" */

/* .dec of a float is the text print shows (#258), every digit with a
   point, after its sign (#558): +2.0, not %+.17g's +2, which pastes back
   as an integer, and its point is '.' whatever the C locale's; text is
   kv_f64_text's or kv_f32_text's, 25 bytes at the longest */
static uint8_t *signed_text(const char *text, uint8_t *buf) {
    char *p = (char *)buf;
    if (text[0] != '-' && strcmp(text, "nan"))
        *p++ = '+';
    strcpy(p, text); /* kelvinc sizes buf for the longest text */
    return buf;
}

uint8_t *kv_dec_f32(float v, uint8_t *buf) {
    char t[96];
    return signed_text(kv_f32_text(v, t), buf);
}

uint8_t *kv_dec_f64(double v, uint8_t *buf) {
    char t[96];
    return signed_text(kv_f64_text(v, t), buf);
}

/* .hex of a float is a hex float with the sign of its value, +0x1.8p+1,
   its value exactly: 0x1, the bits after its first 1 as hex digits, the
   last zeros left out, and the power of 2 of that 1, with its sign but of
   0, +0x1p0 (#603). Kelvin writes it itself (#607), where it was C's %a
   with the p+0 mended: a subnormal is written as any other, +0x1p-1074,
   its first 1 found, as a BigFloat's is, whatever the C library does,
   glibc's %a writing it 0x0.0000000000001p-1022. A zero is 0x0p0, an
   infinity inf, each with its sign, and a NaN nan */
static uint8_t *hex_text(double v, uint8_t *buf) {
    char *p = (char *)buf;
    if (isnan(v)) {
        strcpy(p, "nan");
        return buf;
    }
    uint64_t bits;
    memcpy(&bits, &v, sizeof bits);
    *p++ = bits >> 63 ? '-' : '+';
    uint64_t frac = bits & 0xfffffffffffffull;
    int field = (int)(bits >> 52 & 0x7ff), e = field - 1023;
    if (field == 0x7ff) {
        strcpy(p, "inf");
        return buf;
    }
    if (!field && !frac) {
        strcpy(p, "0x0p0");
        return buf;
    }
    if (!field) { /* a subnormal: its first 1 brought to the place of a normal's */
        e = -1022;
        while (!(frac >> 52)) {
            frac <<= 1;
            e--;
        }
        frac &= 0xfffffffffffffull;
    }
    *p++ = '0';
    *p++ = 'x';
    *p++ = '1';
    if (frac) {
        *p++ = '.';
        for (int shift = 48; shift >= 0; shift -= 4) {
            *p++ = "0123456789abcdef"[frac >> shift & 0xf];
            if (!(frac & ((1ull << shift) - 1))) /* zeros alone after it */
                break;
        }
    }
    *p++ = 'p';
    if (e)
        *p++ = e < 0 ? '-' : '+';
    snprintf(p, 8, "%d", e < 0 ? -e : e);
    return buf;
}

uint8_t *kv_hex_f32(float v, uint8_t *buf) { return hex_text(v, buf); }
uint8_t *kv_hex_f64(double v, uint8_t *buf) { return hex_text(v, buf); }

/* ---------- p.hex (#37) ---------- */

uint8_t *kv_hex_addr(uintptr_t v, uint8_t *buf) {
    char digits_buf[132];
    digits(v, 16, false, digits_buf);
    size_t width = 2 * sizeof v, n = strlen(digits_buf);
    char *out = (char *)buf;
    out[0] = '0';
    out[1] = 'x';
    memset(out + 2, '0', width - n);
    strcpy(out + 2 + width - n, digits_buf);
    return buf;
}

uint8_t *kv_hex_ptr(const volatile void *p, uint8_t *buf) { return kv_hex_addr((uintptr_t)p, buf); }

/* ---------- numbers from text (#36) ---------- */

/* The text after leading spaces and a sign, which *neg tells, past
   Kelvin's own 0o and 0b in base 8 and 2 (strtoull skips 0x in base 16
   itself); NULL when no digit can follow */
static const char *digits_of(const void *text, long long base, bool *neg) {
    const char *s = text;
    *neg = false;
    if (!s || base < 2 || base > 36)
        return NULL;
    while (isspace((unsigned char)*s))
        s++;
    if (*s == '+' || *s == '-')
        *neg = *s++ == '-';
    if (s[0] == '0' && ((base == 8 && (s[1] == 'o' || s[1] == 'O')) || (base == 2 && (s[1] == 'b' || s[1] == 'B'))))
        s += 2;
    return isalnum((unsigned char)*s) ? s : NULL; /* no second sign or space, as in strtol */
}

/* The magnitude of the integer at the start of text, as strtoull reads
   it; *over tells that it did not fit */
static unsigned long long magnitude_of(const void *text, long long base, bool *neg, bool *over) {
    const char *s = digits_of(text, base, neg);
    *over = false;
    if (!s)
        return 0;
    int saved = errno;
    errno = 0;
    char *end;
    unsigned long long m = strtoull(s, &end, (int)base);
    *over = errno == ERANGE;
    errno = saved;
    return end == s ? 0 : m;
}

int64_t kv_text_int(const void *text, long long base, int64_t min, int64_t max) {
    bool neg, over;
    unsigned long long m = magnitude_of(text, base, &neg, &over);
    unsigned long long lowest = (unsigned long long)-(min + 1) + 1; /* -min, without overflow */
    if (neg && (over || m > lowest)) {
        errno = ERANGE;
        return min;
    }
    if (neg)
        return m == lowest ? min : -(int64_t)m;
    if (over || m > (unsigned long long)max) {
        errno = ERANGE;
        return max;
    }
    return (int64_t)m;
}

uint64_t kv_text_uint(const void *text, long long base, uint64_t max) {
    bool neg, over;
    unsigned long long m = magnitude_of(text, base, &neg, &over);
    if (neg && m) { /* below 0, the lowest an unsigned type has */
        errno = ERANGE;
        return 0;
    }
    if (over || m > max) {
        errno = ERANGE;
        return max;
    }
    return m;
}

double kv_text_f64(const void *text) { return text ? strtod(text, NULL) : 0; }
float kv_text_f32(const void *text) { return text ? strtof(text, NULL) : 0; }
long double kv_text_f80(const void *text) { return text ? strtold(text, NULL) : 0; } /* clongdouble(text) (#810) */

static int digit_value(char c) {
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return 99;
}

/* The same for i128 and u128, which strtoull is too narrow for: digits
   are read one by one, with 0x skipped in base 16 as strtoull skips it */
static unsigned __int128 magnitude128(const void *text, long long base, bool *neg, bool *over) {
    const char *s = digits_of(text, base, neg);
    *over = false;
    if (!s)
        return 0;
    if (base == 16 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') && digit_value(s[2]) < 16)
        s += 2;
    unsigned __int128 m = 0, all = ~(unsigned __int128)0;
    for (int d; (d = digit_value(*s)) < base; s++) {
        if (m > (all - (unsigned)d) / (unsigned)base)
            *over = true;
        else
            m = m * (unsigned)base + (unsigned)d;
    }
    return m;
}

__int128 kv_text_i128(const void *text, long long base) {
    bool neg, over;
    unsigned __int128 m = magnitude128(text, base, &neg, &over);
    unsigned __int128 lowest = (unsigned __int128)1 << 127; /* -min */
    __int128 max = (__int128)(lowest - 1), min = -max - 1;
    if (neg && (over || m > lowest)) {
        errno = ERANGE;
        return min;
    }
    if (neg)
        return m == lowest ? min : -(__int128)m;
    if (over || m > (unsigned __int128)max) {
        errno = ERANGE;
        return max;
    }
    return (__int128)m;
}

unsigned __int128 kv_text_u128(const void *text, long long base) {
    bool neg, over;
    unsigned __int128 m = magnitude128(text, base, &neg, &over);
    if (neg && m) {
        errno = ERANGE;
        return 0;
    }
    if (over) {
        errno = ERANGE;
        return ~(unsigned __int128)0;
    }
    return m;
}

/* ---------- values of types kelvinc cannot see ---------- */

uint8_t *kv_cstr_kind(const void *p, int kind, size_t size, uint8_t *buf) {
    switch (kind) {
    case KV_K_BOOL: return kv_cstr_bool(*(const bool *)p, buf);
    case KV_K_CHAR: return kv_cstr_char(*(const char *)p, buf);
    case KV_K_SCHAR: return kv_cstr_i64(*(const signed char *)p, buf);
    case KV_K_UCHAR: return kv_cstr_u64(*(const unsigned char *)p, buf);
    case KV_K_SHORT: return kv_cstr_i64(*(const short *)p, buf);
    case KV_K_USHORT: return kv_cstr_u64(*(const unsigned short *)p, buf);
    case KV_K_INT: return kv_cstr_i64(*(const int *)p, buf);
    case KV_K_UINT: return kv_cstr_u64(*(const unsigned *)p, buf);
    case KV_K_LONG: return kv_cstr_i64(*(const long *)p, buf);
    case KV_K_ULONG: return kv_cstr_u64(*(const unsigned long *)p, buf);
    case KV_K_LLONG: return kv_cstr_i64(*(const long long *)p, buf);
    case KV_K_ULLONG: return kv_cstr_u64(*(const unsigned long long *)p, buf);
    case KV_K_I128: return kv_cstr_i128(*(const __int128 *)p, buf);
    case KV_K_U128: return kv_cstr_u128(*(const unsigned __int128 *)p, buf);
    case KV_K_FLOAT: return kv_cstr_f32(*(const float *)p, buf);
    case KV_K_DOUBLE: return kv_cstr_f64(*(const double *)p, buf);
    case KV_K_LDOUBLE: return kv_cstr_f80(*(const long double *)p, buf);
    /* text inside a value, quoted as a cstr's (#259) */
    case KV_K_STR: kv_cstr_quoted_str(*(const char *const *)p, buf); return buf;
    case KV_K_CHARS: {
        size_t n = 0; /* up to a NUL, or the end of the array */
        while (n < size && ((const char *)p)[n])
            n++;
        quoted_into((const uint8_t *)p, n, KV_CSTR_STR, false, buf);
        return buf;
    }
    case KV_K_PTR: return kv_cstr_ptr(*(const void *const *)p, buf);
    case KV_K_CF: return kv_cstr_cf(*(const float _Complex *)p, buf);
    case KV_K_CD: return kv_cstr_cd(*(const double _Complex *)p, buf);
    case KV_K_CLD: return kv_cstr_cld(*(const long double _Complex *)p, buf);
    default: return put(buf, "{...}");
    }
}

/* String(n) of a number or a bool (#158): its text, as print shows it */
kv_string kv_string_bool(bool v) {
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_bool(v, buf));
}
kv_string kv_string_i64(long long v) {
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_i64(v, buf));
}
kv_string kv_string_u64(unsigned long long v) {
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_u64(v, buf));
}
kv_string kv_string_f32(float v) {
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_f32(v, buf));
}
kv_string kv_string_f64(double v) {
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_f64(v, buf));
}
kv_string kv_string_f80(long double v) { /* String(x) of a clongdouble (#810) */
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_f80(v, buf));
}
kv_string kv_string_i128(__int128 v) { /* String(x) of an i128 (#886) */
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_i128(v, buf));
}
kv_string kv_string_u128(unsigned __int128 v) { /* and of a u128 (#886) */
    uint8_t buf[KV_CSTR_SCALAR];
    return kv_string_text(kv_cstr_u128(v, buf));
}

/* s.escape() and s.unescape() (#164) are written in Kelvin, in
   runtime/string.k (#290) */

/* s.find(text), s.has(text), s.starts(text), s.ends(text) and s.trim()
   (#177) are written in Kelvin, in runtime/string.k (#289) */

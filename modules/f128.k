// modules/f128.k - IEEE 754's binary128 (#811), the prelude's: a floating-point
// number of 113 bits of significand and 15 of exponent, the same bits on
// every platform, written in Kelvin alone, in integer arithmetic. C's own
// 128-bit float is not asked: Apple's clang has none, and C's long double
// is another size on each platform (clongdouble, #810).
// Built by kelvinc --prelude into f128.kh and an object that libkelvin
// holds; a program that names f128 or float128 has it with no import.
// cf128, a complex number of two f128s (#832), is at its end, and a
// program that names cf128 or complexFloat128 has the module too.
//
//     let x = f128("0.1")                         // the nearest f128 to a tenth
//     println(x)                                  // 0.100000000000000000000000000000000005
//     println(f128(1) / 3, " ", f128(2).sqrt())   // 0.333333333333333333333333333333333317 1.41421356237309504880168872420969798
//     println(x.f64, " ", f128(1.5).i64, " ", x < 1)   // 0.10000000000000001 1 true
//
// An f128 is a plain value of 16 bytes, two u64s, lo the low half: on a
// little-endian machine its bytes are those of C's _Float128, where C has
// one. Every result is the nearest f128, a tie to the even one: + - * /
// and the square root (#812), of the significands as integers. Its text
// is every digit, 36 of them, as an f64's is its 17, read and written
// exactly by the prelude's BigInt. Its functions, exp, log, pow and
// their kin (#835), are reckoned in a working number of 256 bits, of
// the file's own, and rounded once.
#import <BigInt>

struct f128 {
    lo: u64
    hi: u64
}

typealias float128 = f128

// ---------- its bits ----------

// all 128 bits as one integer, the sign the top one; and back
let f128_raw(x:f128):u128 { ((x.hi as u128) << 64) | (x.lo as u128) }
let f128_of_raw(b:u128):f128 { (f128){b as u64, (b >> 64) as u64} }

// the exponent's 15 bits, the fraction's 112, and whether the sign is set
let f128_exp_of(x:f128):i64 { ((x.hi >> 48) & 0x7fff) as i64 }
let f128_frac_of(x:f128):u128 { (((x.hi & 0xffffffffffff) as u128) << 64) | (x.lo as u128) }
let f128_neg_of(x:f128):bool { (x.hi >> 63) == 1 }

// a finite number is sig * 2^pow: its significand, with the leading 1
// where it is no subnormal, and the power of 2 of its last bit
let f128_sig(x:f128):u128 {
    let f:u128 = f128_frac_of(x)
    return f128_exp_of(x) == 0 ? f : f | ((1 as u128) << 112)
}
let f128_pow(x:f128):i64 {
    let e:i64 = f128_exp_of(x)
    return (e == 0 ? 1 : e) - 16383 - 112
}

// the place of the top bit that is set in v, which is not 0: 0 to 127
let f128_top(v:u128):i64 {
    var n:i64 = 0
    var w:u128 = v
    if (w >> 64) != 0 { n += 64; w >>= 64 }
    if (w >> 32) != 0 { n += 32; w >>= 32 }
    if (w >> 16) != 0 { n += 16; w >>= 16 }
    if (w >> 8) != 0 { n += 8; w >>= 8 }
    if (w >> 4) != 0 { n += 4; w >>= 4 }
    if (w >> 2) != 0 { n += 2; w >>= 2 }
    if (w >> 1) != 0 { n += 1 }
    return n
}

// the f128 nearest sig * 2^exp, negated where neg, a tie to the even
// one: sig any 128 bits, and sticky whether bits below them were lost,
// which breaks a tie upward. Past the greatest it is an infinity; below
// the least normal it is a subnormal, and at last 0
let f128_pack(neg:bool, exp:i64, sig:u128, sticky:bool):f128 {
    let s:u64 = neg ? (1 as u64) << 63 : 0
    if sig == 0 { return (f128){0, s} }
    let e:i64 = f128_top(sig) + exp                     // the top bit's power of 2
    var q:i64 = e - 112                                 // the last kept bit's: no lower than a subnormal's
    if q < -16494 { q = -16494 }
    let shift:i64 = q - exp                             // the bits of sig that are dropped
    var m:u128 = 0
    if shift <= 0 {
        m = sig << (0 - shift)
    } else if shift < 128 {
        m = sig >> shift
        let half:u128 = (1 as u128) << (shift - 1)
        let rest:u128 = sig & (((1 as u128) << shift) - 1)
        if rest > half || (rest == half && (sticky || (m & 1) == 1)) { m += 1 }
    } else if shift == 128 {
        let half:u128 = (1 as u128) << 127
        if sig > half || (sig == half && sticky) { m = 1 }
    }
    if m == ((1 as u128) << 113) {                      // rounded up to the next power of 2
        m >>= 1
        q += 1
    }
    if m == 0 { return (f128){0, s} }
    if m < ((1 as u128) << 112) { return f128_of_raw(m | ((s as u128) << 64)) }   // a subnormal: no leading 1, the exponent's bits 0
    let be:i64 = q + 112 + 16383
    if be >= 32767 { return (f128){0, s | ((0x7fff as u64) << 48)} }              // an infinity
    return f128_of_raw((m & (((1 as u128) << 112) - 1)) | ((be as u128) << 112) | ((s as u128) << 64))
}

// ---------- making one ----------

// of an integer: exact up to 113 bits, the nearest past them
let f128(n:i128):f128 {
    let neg = n < 0
    let mag:u128 = neg ? 0 - (n as u128) : n as u128
    return f128_pack(neg, 0, mag, false)
}
let f128(n:u128):f128 { f128_pack(false, 0, n, false) }
let f128(n:i64):f128 { f128(n as i128) }
let f128(n:u64):f128 { f128_pack(false, 0, n as u128, false) }
let f128(n:i32):f128 { f128(n as i128) }
let f128(n:u32):f128 { f128_pack(false, 0, n as u128, false) }
let f128(n:i16):f128 { f128(n as i128) }
let f128(n:u16):f128 { f128_pack(false, 0, n as u128, false) }
let f128(n:i8):f128 { f128(n as i128) }
let f128(n:u8):f128 { f128_pack(false, 0, n as u128, false) }

// of an f64 or an f32, exactly: every one of them is an f128
let f128(x:f64):f128 {
    let s:u64 = x.sign < 0 ? (1 as u64) << 63 : 0
    if x.isNaN { return (f128){0, 0x7fff800000000000} }
    if x.isInfinite { return (f128){0, s | ((0x7fff as u64) << 48)} }
    if x == 0.0 { return (f128){0, s} }
    return f128_pack(x.sign < 0, x.exponent, x.significand as u128, false)
}
let f128(x:f32):f128 { f128(x as f64) }

// ---------- comparing ----------

// -1, 0 or 1 as a is below b, equal to it or above it; 2 where either is
// a NaN, which has no order. The two zeros are equal
let f128_cmp(a:f128, b:f128):i64 {
    if (f128_exp_of(a) == 0x7fff && f128_frac_of(a) != 0) || (f128_exp_of(b) == 0x7fff && f128_frac_of(b) != 0) { return 2 }
    let mask:u128 = ((1 as u128) << 127) - 1
    let ma:u128 = f128_raw(a) & mask
    let mb:u128 = f128_raw(b) & mask
    if ma == 0 && mb == 0 { return 0 }
    let na = f128_neg_of(a)
    let nb = f128_neg_of(b)
    if na != nb { return na ? -1 : 1 }
    if ma == mb { return 0 }
    return (ma < mb) != na ? -1 : 1
}

// the magnitude of a finite number's integer part, toward zero; every
// bit set where it is past 128 bits
let f128_mag(x:f128):u128 {
    let m:u128 = f128_sig(x)
    let q:i64 = f128_pow(x)
    if m == 0 { return 0 }
    if q >= 0 { return f128_top(m) + q > 127 ? ~(0 as u128) : m << q }
    return q <= -128 ? 0 : m >> (0 - q)
}

// ---------- arithmetic ----------

// a finite number that is not 0 as sig * 2^pow with its top bit at
// place 112: a subnormal's significand is moved up to it
struct f128_parts {
    sig: u128
    pow: i64
}
let f128_parts(x:f128):f128_parts {
    var m:u128 = f128_sig(x)
    var q:i64 = f128_pow(x)
    let top:i64 = f128_top(m)
    if top < 112 {
        m = m << (112 - top)
        q -= 112 - top
    }
    return (f128_parts){m, q}
}

let f128_is_nan(x:f128):bool { f128_exp_of(x) == 0x7fff && f128_frac_of(x) != 0 }
let f128_is_inf(x:f128):bool { f128_exp_of(x) == 0x7fff && f128_frac_of(x) == 0 }
let f128_is_zero(x:f128):bool { (f128_raw(x) << 1) == 0 }
let f128_a_nan():f128 { (f128){0, 0x7fff800000000000} }
let f128_an_inf(neg:bool):f128 { (f128){0, (neg ? (1 as u64) << 63 : 0) | ((0x7fff as u64) << 48)} }
let f128_a_zero(neg:bool):f128 { (f128){0, neg ? (1 as u64) << 63 : 0} }

// a + b, the nearest: the smaller is moved down to the greater's bits,
// three more kept below, the last of them whether any bit was lost
let f128_add(a:f128, b:f128):f128 {
    if f128_is_nan(a) || f128_is_nan(b) { return f128_a_nan() }
    let na = f128_neg_of(a)
    let nb = f128_neg_of(b)
    if f128_is_inf(a) { return f128_is_inf(b) && na != nb ? f128_a_nan() : a }   // inf - inf is a NaN
    if f128_is_inf(b) { return b }
    if f128_is_zero(a) { return f128_is_zero(b) ? f128_a_zero(na && nb) : b }     // -0 + -0 is -0, any other two zeros 0
    if f128_is_zero(b) { return a }
    var x = f128_parts(a)
    var y = f128_parts(b)
    var nx = na
    var ny = nb
    if x.pow < y.pow || (x.pow == y.pow && x.sig < y.sig) {                       // x the greater in magnitude
        let t = x
        x = y
        y = t
        nx = nb
        ny = na
    }
    let d:i64 = x.pow - y.pow
    let big:u128 = x.sig << 3
    var small:u128 = y.sig << 3
    if d >= 120 {
        small = 1
    } else if d > 0 {
        let lost = (small & (((1 as u128) << d) - 1)) != 0
        small = (small >> d) | (lost ? 1 : 0)
    }
    if nx == ny { return f128_pack(nx, x.pow - 3, big + small, false) }
    if big == small { return f128_a_zero(false) }                                 // x - x is 0, not -0
    return f128_pack(nx, x.pow - 3, big - small, false)
}

// a * b, the nearest: the 226 bits of the two significands' product,
// its top 128 kept and whether a bit below them is set
let f128_mul(a:f128, b:f128):f128 {
    if f128_is_nan(a) || f128_is_nan(b) { return f128_a_nan() }
    let neg = f128_neg_of(a) != f128_neg_of(b)
    if f128_is_inf(a) || f128_is_inf(b) {
        return f128_is_zero(a) || f128_is_zero(b) ? f128_a_nan() : f128_an_inf(neg)   // inf * 0 is a NaN
    }
    if f128_is_zero(a) || f128_is_zero(b) { return f128_a_zero(neg) }
    let x = f128_parts(a)
    let y = f128_parts(b)
    let mask:u128 = ((1 as u128) << 64) - 1
    let x0:u128 = x.sig & mask
    let x1:u128 = x.sig >> 64
    let y0:u128 = y.sig & mask
    let y1:u128 = y.sig >> 64
    let p00:u128 = x0 * y0
    let mid:u128 = x0 * y1 + x1 * y0                    // 114 bits at most
    let lo:u128 = p00 + (mid << 64)
    let hi:u128 = x1 * y1 + (mid >> 64) + (lo < p00 ? 1 : 0)
    let top:u128 = (hi << 30) | (lo >> 98)              // the product's bits from place 98 up
    let sticky = (lo & (((1 as u128) << 98) - 1)) != 0
    return f128_pack(neg, x.pow + y.pow + 98, top, sticky)
}

// one step of a long division (#826): k bits of the quotient of r * 2^k
// by d, r below d, d of 113 bits, and what is left, in r. The guess is
// of the two's top 63 bits, the divisor's one more, so it is never
// above the quotient and 1 below it at most; what is left is reckoned
// in 128 bits that wrap, and is right since it is less than three d's
let f128_div_step(r:u128^, d:u128, k:i64):u128 {
    var q:u128 = ((r^ >> 50) << k) / ((d >> 50) + 1)
    var left:u128 = (r^ << k) - q * d
    while left >= d {
        left -= d
        q += 1
    }
    r^ = left
    return q
}

// a / b, the nearest: the quotient of the two significands, 116 bits, a
// first bit and two steps of 58 and of 57 (#826), where it was a bit at
// a time; and whether a remainder is left
let f128_div(a:f128, b:f128):f128 {
    if f128_is_nan(a) || f128_is_nan(b) { return f128_a_nan() }
    let neg = f128_neg_of(a) != f128_neg_of(b)
    if f128_is_inf(a) { return f128_is_inf(b) ? f128_a_nan() : f128_an_inf(neg) }   // inf / inf is a NaN
    if f128_is_inf(b) { return f128_a_zero(neg) }
    if f128_is_zero(b) { return f128_is_zero(a) ? f128_a_nan() : f128_an_inf(neg) } // 0 / 0 is a NaN, x / 0 an infinity
    if f128_is_zero(a) { return f128_a_zero(neg) }
    let x = f128_parts(a)
    let y = f128_parts(b)
    var r:u128 = x.sig
    var q:u128 = 0
    if r >= y.sig {
        r -= y.sig
        q = 1
    }
    q = (q << 58) | f128_div_step(&r, y.sig, 58)
    q = (q << 57) | f128_div_step(&r, y.sig, 57)
    return f128_pack(neg, x.pow - y.pow - 115, q, r != 0)
}

// the whole square root of n, which is 2^114 or more and below 2^116:
// Newton's steps down from 2^58, which is above it, until one does not
// go down
let f128_root_small(n:u128):u128 {
    var x:u128 = (1 as u128) << 58
    while true {
        let y:u128 = (x + n / x) >> 1
        if y >= x { break }
        x = y
    }
    return x
}

// a % b, C's fmod, exact (#823): what is left of a when b is taken from
// it a whole number of times, toward zero, so of a's sign and less than
// b in magnitude. The significands are whole numbers of b's last bit:
// a's, moved up by as many bits as the two are apart, is divided by
// b's, in 128 bits where it fits and by BigInt past them. Of an
// infinity, and by 0, a NaN; by an infinity, a itself
let f128_rem(a:f128, b:f128):f128 {
    if f128_is_nan(a) || f128_is_nan(b) || f128_is_inf(a) || f128_is_zero(b) { return f128_a_nan() }
    if f128_is_inf(b) || f128_is_zero(a) { return a }
    let x = f128_parts(a)
    let y = f128_parts(b)
    let k:i64 = x.pow - y.pow
    if k < 0 { return a }                                // a is the lesser: all of it is left
    var r:u128 = 0
    if k <= 14 {
        r = (x.sig << k) % y.sig
    } else {
        let n = BigInt(x.sig as i128) << k
        let m = n % BigInt(y.sig as i128)
        r = f128_low(m)
    }
    if r == 0 { return f128_a_zero(f128_neg_of(a)) }
    return f128_pack(f128_neg_of(a), y.pow, r, false)
}

// the square root of x, the nearest: the integer square root of its
// significand moved up, 116 bits, and whether it is short of it. Of a
// negative number a NaN, of -0.0 itself. The root is reckoned in 128-bit
// integers (#826), where it was BigInt's: the number under it is four
// digits of 58 bits, the low two 0; the root of the top two is the
// root's top digit, s, with r left, and r * 2^58 over twice s its low
// one, q, with u left; u * 2^58 less q's square is left of the whole,
// and where that is below 0 the root is one less (Zimmermann's step)
let f128_sqrt(x:f128):f128 {
    if f128_is_nan(x) || f128_is_zero(x) { return x }
    if f128_neg_of(x) { return f128_a_nan() }
    if f128_is_inf(x) { return x }
    let p = f128_parts(x)
    var up:i64 = 118                                     // the significand's 113 bits and 118 more, or 119: an even power left
    if ((p.pow - up) & 1) != 0 { up += 1 }
    let top:u128 = p.sig << (up - 116)                   // the top two digits: 115 bits or 116
    let s:u128 = f128_root_small(top)
    let r:u128 = top - s * s
    let twice:u128 = s << 1
    let num:u128 = r << 58
    let q:u128 = num / twice
    let u:u128 = num - q * twice
    var root:u128 = (s << 58) + q
    var left:i128 = ((u << 58) as i128) - ((q * q) as i128)
    if left < 0 {
        left += ((root << 1) as i128) - 1
        root -= 1
    }
    return f128_pack(false, (p.pow - up) / 2, root, left != 0)
}
let sqrt(x:f128):f128 { f128_sqrt(x) }

// ---------- its text ----------

// the bits a non-negative BigInt takes, 0 of 0; and its low 128
let f128_bitlen(b:lent BigInt):i64 {
    var k:i64 = b.limbs.count as i64 - 1
    while k >= 0 && b.limbs[k] == 0 { k -= 1 }
    if k < 0 { return 0 }
    return k * 64 + f128_top(b.limbs[k] as u128) + 1
}
let f128_low(b:lent BigInt):u128 {
    let l0:u128 = b.limbs.count > 0 ? b.limbs[0] as u128 : 0
    let l1:u128 = b.limbs.count > 1 ? b.limbs[1] as u128 : 0
    return (l1 << 64) | l0
}

// sig * 2^pow over 10^(x10 - 35), to the nearest integer, a tie to the
// even one: the 36 digits of a number whose first digit is of 10^x10
let f128_digits(sig:u128, pow:i64, x10:i64):BigInt {
    var num = BigInt(sig as i128)
    var den = BigInt(1)
    if pow >= 0 { num = num << pow } else { den = den << (0 - pow) }
    let scale:i64 = 35 - x10
    if scale >= 0 { num = num * BigInt(10).pow(scale) } else { den = den * BigInt(10).pow(0 - scale) }
    var q = num / den
    let r = num % den
    let twice = r + r
    if twice > den || (twice == den && !(q % 2).isZero) { q += 1 }
    return q
}

// an f128's text, as an f64's is written (#258, #259), of 36 digits:
// every digit it takes to read it back, the zeros at their end left out,
// with a point always, 1.0; an exponent where it is past 2^113 or below
// 0.0001, 1e+40; inf, -inf and nan
let f128_text(x:f128):String {
    if f128_exp_of(x) == 0x7fff && f128_frac_of(x) != 0 { return $"nan" }
    let neg = f128_neg_of(x)
    if f128_exp_of(x) == 0x7fff { return neg ? $"-inf" : $"inf" }
    let m:u128 = f128_sig(x)
    if m == 0 { return neg ? $"-0.0" : $"0.0" }
    let q:i64 = f128_pow(x)
    let e2:i64 = f128_top(m) + q                        // 2^e2 <= |x| < 2^(e2 + 1)
    var x10:i64 = e2 >= 0 ? e2 * 30103 / 100000 : 0 - ((0 - e2) * 30103 / 100000) - 1   // about its power of 10
    let least = BigInt(10).pow(35)
    let most = BigInt(10).pow(36)
    var d = f128_digits(m, q, x10)
    while d < least || d >= most {
        x10 += d < least ? -1 : 1
        d = f128_digits(m, q, x10)
    }
    let all:String = d.text(10)
    let c:cstr := all.cstr
    var n:i64 = 36
    while n > 1 && c[n - 1] == '0' as u8 { n -= 1 }
    var s = neg ? $"-" : $""
    let plain = (e2 < 113 || (e2 == 113 && (m & (m - 1)) == 0)) && x10 >= -4
    if !plain {
        s += c[0] as u32
        if n > 1 { s += "." }
        for i in 1..<n { s += c[i] as u32 }
        s += x10 < 0 ? "e-" : "e+"
        let ax:i64 = x10 < 0 ? 0 - x10 : x10
        if ax < 10 { s += "0" }
        s += String(ax)
        return s
    }
    if x10 < 0 {
        s += "0."
        for i in 0..<(0 - x10 - 1) { s += "0" }
        for i in 0..<n { s += c[i] as u32 }
        return s
    }
    for i in 0..<(x10 + 1) { s += i < n ? c[i] as u32 : '0' as u32 }
    s += "."
    if n <= x10 + 1 { s += "0" }
    for i in (x10 + 1)..<n { s += c[i] as u32 }
    return s
}

// the nearest f128 to d * 10^e10, d above 0, negated where neg
let f128_ratio(neg:bool, d:lent BigInt, e10:i64):f128 {
    var num = d.copy()
    var den = BigInt(1)
    if e10 >= 0 { num = num * BigInt(10).pow(e10) } else { den = BigInt(10).pow(0 - e10) }
    // a quotient of 116 bits or 117, and whether a remainder is left
    let s:i64 = 116 - (f128_bitlen(num) - f128_bitlen(den))
    if s >= 0 { num = num << s } else { den = den << (0 - s) }
    let q = num / den
    let sticky = !(num % den).isZero
    return f128_pack(neg, 0 - s, f128_low(q), sticky)
}

// whether text[at] starts word, lower case, in either case: where it
// ends, or -1
let f128_word(text:cstr, at:i64, word:cstr):i64 {
    var k:i64 = 0
    while word[k] != 0 {
        if (text[at + k] | 32) != word[k] { return 0 - 1 }
        k += 1
    }
    return at + k
}

// a digit's value in base 16, or 99
let f128_hex_digit(c:u8):i64 {
    if c >= '0' as u8 && c <= '9' as u8 { return (c - '0' as u8) as i64 }
    let l:u8 = c | 32
    if l >= 'a' as u8 && l <= 'f' as u8 { return (l - 'a' as u8) as i64 + 10 }
    return 99
}

// an exponent's digits at text[at], after its e or p: a sign or none,
// then digits; its value in e, kept within what any f128 needs, and
// where it ends, or -1 where there is no digit
struct f128_exponent {
    e: i64
    end: i64
}
let f128_exponent(text:cstr, at:i64):f128_exponent {
    var i:i64 = at
    var neg = false
    if text[i] == '-' as u8 {
        neg = true
        i += 1
    } else if text[i] == '+' as u8 {
        i += 1
    }
    if text[i] < '0' as u8 || text[i] > '9' as u8 { return (f128_exponent){0, 0 - 1} }
    var e:i64 = 0
    while text[i] >= '0' as u8 && text[i] <= '9' as u8 {
        if e < 1000000 { e = e * 10 + (text[i] - '0' as u8) as i64 }
        i += 1
    }
    return (f128_exponent){neg ? 0 - e : e, i}
}

// an f128 of its text: a decimal, with a point and an exponent or
// neither, "0.1", "-.5", "1.5e-3"; a hex float, "0x1.8p1"; inf, infinity
// and nan, in any case; blanks at its ends aside. All of the text is
// read, exactly, and then rounded once; text that is none is a NaN
let f128_read(text:cstr):f128 {
    let none:f128 = {0, 0x7fff800000000000}
    var i:i64 = 0
    while text[i] == ' ' as u8 || (text[i] >= 9 && text[i] <= 13) { i += 1 }
    var neg = false
    if text[i] == '-' as u8 {
        neg = true
        i += 1
    } else if text[i] == '+' as u8 {
        i += 1
    }
    let s:u64 = neg ? (1 as u64) << 63 : 0
    var value:f128 = {0, s}
    if f128_word(text, i, "nan") >= 0 {
        i = f128_word(text, i, "nan")
        value = none
    } else if f128_word(text, i, "inf") >= 0 {
        i = f128_word(text, i, "infinity") >= 0 ? f128_word(text, i, "infinity") : f128_word(text, i, "inf")
        value = (f128){0, s | ((0x7fff as u64) << 48)}
    } else if text[i] == '0' as u8 && (text[i + 1] | 32) == 'x' as u8 {
        i += 2
        var h = BigInt(0)
        var e2:i64 = 0
        var seen = false
        while f128_hex_digit(text[i]) < 16 {
            h *= 16
            h += f128_hex_digit(text[i])
            seen = true
            i += 1
        }
        if text[i] == '.' as u8 {
            i += 1
            while f128_hex_digit(text[i]) < 16 {
                h *= 16
                h += f128_hex_digit(text[i])
                e2 -= 4
                seen = true
                i += 1
            }
        }
        if !seen { return none }
        if (text[i] | 32) == 'p' as u8 {
            let x = f128_exponent(text, i + 1)
            if x.end < 0 { return none }
            e2 += x.e
            i = x.end
        }
        if !h.isZero {
            var sticky = false
            let bl:i64 = f128_bitlen(h)
            if bl > 120 {                                // more bits than fit: the top 120, and whether the rest were set
                let sh:i64 = bl - 120
                sticky = !(h & ((BigInt(1) << sh) - 1)).isZero
                h = h >> sh
                e2 += sh
            }
            value = f128_pack(neg, e2, f128_low(h), sticky)
        }
    } else {
        var d = BigInt(0)
        var e10:i64 = 0
        var nd:i64 = 0                                   // its digits from the first that is not 0
        var seen = false
        while text[i] >= '0' as u8 && text[i] <= '9' as u8 {
            d *= 10
            d += (text[i] - '0' as u8) as i64
            if nd > 0 || text[i] != '0' as u8 { nd += 1 }
            seen = true
            i += 1
        }
        if text[i] == '.' as u8 {
            i += 1
            while text[i] >= '0' as u8 && text[i] <= '9' as u8 {
                d *= 10
                d += (text[i] - '0' as u8) as i64
                if nd > 0 || text[i] != '0' as u8 { nd += 1 }
                e10 -= 1
                seen = true
                i += 1
            }
        }
        if !seen { return none }
        if (text[i] | 32) == 'e' as u8 {
            let x = f128_exponent(text, i + 1)
            if x.end < 0 { return none }
            e10 += x.e
            i = x.end
        }
        if !d.isZero {
            if nd + e10 > 4940 {                         // past the greatest, about 1.19e4932
                value = (f128){0, s | ((0x7fff as u64) << 48)}
            } else if nd + e10 >= -4970 {                // below it, less than half the least, about 6.5e-4966: 0
                value = f128_ratio(neg, d, e10)
            }
        }
    }
    while text[i] == ' ' as u8 || (text[i] >= 9 && text[i] <= 13) { i += 1 }
    if text[i] != 0 { return none }
    return value
}
let f128(text:cstr):f128 { f128_read(text) }
let f128(text:const String^):f128 { f128_read(text^.cstr) }

// ---------- its parts, and its whole numbers ----------

// of its three integers (#598), as an f64's: the number nearest sign *
// significand * 2^exponent, a tie to the even one. A negative
// significand's sign is taken with the sign's, and a zero has the
// sign's; a sign that is neither -1 nor 1 makes a NaN
let f128(sign:i64, exponent:i64, significand:i128):f128 {
    if sign != 1 && sign != -1 { return f128_a_nan() }
    var neg = sign < 0
    var mag:u128 = significand as u128
    if significand < 0 {
        neg = !neg
        mag = 0 - (significand as u128)
    }
    if mag == 0 { return f128_a_zero(neg) }
    return f128_pack(neg, exponent, mag, false)
}

// how many of v's low bits are 0, v not 0
let f128_low_zeros(v:u128):i64 {
    var n:i64 = 0
    var w:u128 = v
    while (w & 1) == 0 {
        w >>= 1
        n += 1
    }
    return n
}

// a number's odd significand (#598), an i128: 0 of a zero and of a NaN,
// 1 of an infinity
let f128_odd(x:f128):i128 {
    if f128_exp_of(x) == 0x7fff { return f128_frac_of(x) == 0 ? 1 : 0 }
    if f128_is_zero(x) { return 0 }
    let m:u128 = f128_sig(x)
    return (m >> f128_low_zeros(m)) as i128
}

// x as a whole number: toward zero (0), down (1), up (2), or to the
// nearest, a half away from zero (3), as C's trunc, floor, ceil and
// round. An infinity, a NaN and a zero are themselves, and a result of
// 0 keeps x's sign
let f128_whole(x:f128, how:i64):f128 {
    if f128_exp_of(x) == 0x7fff || f128_is_zero(x) { return x }
    let neg = f128_neg_of(x)
    let m:u128 = f128_sig(x)
    let q:i64 = f128_pow(x)
    if q >= 0 { return x }
    let down:i64 = 0 - q                                // the bits below the point
    var whole:u128 = down >= 128 ? 0 : m >> down
    let rest:u128 = down >= 128 ? m : m & (((1 as u128) << down) - 1)
    var up = false
    if how == 1 { up = neg && rest != 0 }
    if how == 2 { up = !neg && rest != 0 }
    if how == 3 { up = down <= 128 && rest >= ((1 as u128) << (down - 1)) }
    if up { whole += 1 }
    if whole == 0 { return f128_a_zero(neg) }
    return f128_pack(neg, 0, whole, false)
}

// its hex float, with a sign always, as an f64's (#603, #607): +0x1.8p+1,
// the digits after its first 1, the zeros at their end left out, and the
// power of 2 of that 1, with its sign but of 0, +0x1p0; a subnormal by
// its first 1 too; +0x0p0, +inf, -inf, nan
let f128_hex(x:f128):String {
    if f128_is_nan(x) { return $"nan" }
    var s = f128_neg_of(x) ? $"-" : $"+"
    if f128_is_inf(x) {
        s += "inf"
        return s
    }
    if f128_is_zero(x) {
        s += "0x0p0"
        return s
    }
    let m:u128 = f128_sig(x)
    let top:i64 = f128_top(m)
    let e:i64 = top + f128_pow(x)
    var frac:u128 = top == 0 ? 0 : m & (((1 as u128) << top) - 1)
    var bits:i64 = top
    let pad:i64 = (4 - bits % 4) % 4
    frac = frac << pad
    bits += pad
    while bits > 0 && (frac & 15) == 0 {
        frac >>= 4
        bits -= 4
    }
    s += "0x1"
    if bits > 0 { s += "." }
    let digits:cstr := "0123456789abcdef"
    while bits > 0 {
        bits -= 4
        s += digits[((frac >> bits) & 15) as i64] as u32
    }
    s += "p"
    if e != 0 { s += e < 0 ? "-" : "+" }
    s += String(e < 0 ? 0 - e : e)
    return s
}

// from 0.0 up to 1.0, without it, by 113 bits of the system's (#547);
// and from start up to lim, without it: a start not below its limit, a
// NaN or an infinity has no such number, and ends the program
let f128_random():f128 {
    let bits:u128 = (((kv_random_u64() as u128) << 64) | (kv_random_u64() as u128)) >> 15
    return f128_pack(false, -113, bits, false)
}
let f128_random_in(start:f128, lim:f128):f128 {
    let wide:f128 = f128_add(lim, (f128){start.lo, start.hi ~ ((1 as u64) << 63)})
    if f128_cmp(start, lim) != -1 || f128_exp_of(wide) == 0x7fff {
        kv_array_fail("'T.random(start, lim)' takes a start below its limit, both finite, and this has no number between them")
    }
    var x:f128 = f128_add(start, f128_mul(wide, f128_random()))
    while f128_cmp(x, lim) != -1 { x = f128_add(start, f128_mul(wide, f128_random())) }   // rounded up to the limit: drawn again
    return x
}

// ---------- what it has ----------

extend f128 {
    // the three every number of the family has (#596)
    static let zero:Self = {0, 0}
    static let infinity:Self = {0, 0x7fff000000000000}
    static let nan:Self = {0, 0x7fff800000000000}

    // the type's constants, as an f64's (#546) and the mathematics', each
    // the nearest f128: a literal where an f128 goes is one (#813)
    static let pi:Self = 3.14159265358979323846264338327950288419716939937510
    static let tau:Self = 6.28318530717958647692528676655900576839433879875021
    static let e:Self = 2.71828182845904523536028747135266249775724709369995
    static let ln2:Self = 0.69314718055994530941723212145817656807550013436025
    static let ln10:Self = 2.30258509299404568401799145468436420760110148862877
    static let log2e:Self = 1.44269504088896340735992468100189213742664595415298
    static let log10e:Self = 0.43429448190325182765112891891660508229439700580366
    static let sqrt2:Self = 1.41421356237309504880168872420969807856967187537694
    static let signalingNaN:Self = {0, 0x7fff400000000000}
    static let greatestFiniteMagnitude:Self = 0x1.ffffffffffffffffffffffffffffp16383
    static let leastNormalMagnitude:Self = 0x1p-16382
    static let leastNonzeroMagnitude:Self = 0x1p-16494
    static let ulpOfOne:Self = 0x1p-112
    static let max:Self = 0x1.ffffffffffffffffffffffffffffp16383
    static let min:Self = 0x1p-16382
    static let epsilon:Self = 0x1p-112
    static let radix:i64 = 2

    // from 0.0 up to 1.0; from 0.0, or from start, up to lim (#547)
    static let random():Self { f128_random() }
    static let random(lim:Self):Self { f128_random_in((Self){0, 0}, lim) }
    static let random(start:Self, lim:Self):Self { f128_random_in(start, lim) }

    // -1 or 1, an i64, by its sign's bit (#597): a zero's and a NaN's too.
    // x.sign = s sets the bit (#825), with -1 or 1, as an f64's is set:
    // another number ends the program
    var sign:i64 {
        get { f128_neg_of(self) ? -1 : 1 }
        set(s) {
            if s != 1 && s != -1 { kv_array_fail("'.sign' of an f128 is -1 or 1, and this set is neither") }
            self.hi = (self.hi & 0x7fffffffffffffff) | (s < 0 ? (1 as u64) << 63 : 0)
        }
    }
    // its magnitude: the sign's bit cleared
    let abs:Self { (Self){self.lo, self.hi & 0x7fffffffffffffff} }
    // the two integers it is with its sign (#598): self is sign *
    // significand * 2^exponent, the significand odd, below 2^113, an i128;
    // a zero's are 0 and 0, an infinity's 0 and 1, a NaN's 0 and 0.
    // x.exponent = e and x.significand = s set x (#825), as an f64's
    // are set: to the number of its sign and the other of the two,
    // f128(sign, exponent, significand)'s
    var exponent:i64 {
        get {
            if f128_exp_of(self) == 0x7fff || f128_is_zero(self) { return 0 }
            return f128_pow(self) + f128_low_zeros(f128_sig(self))
        }
        set(e) {
            let r = f128(f128_neg_of(self) ? -1 : 1, e, f128_odd(self))
            self.lo = r.lo
            self.hi = r.hi
        }
    }
    var significand:i128 {
        get { f128_odd(self) }
        set(s) {
            var e:i64 = 0
            if f128_exp_of(self) != 0x7fff && !f128_is_zero(self) { e = f128_pow(self) + f128_low_zeros(f128_sig(self)) }
            let r = f128(f128_neg_of(self) ? -1 : 1, e, s)
            self.lo = r.lo
            self.hi = r.hi
        }
    }

    // its text with a sign always, +2.0, and its hex float, +0x1p+1
    let dec:String {
        if f128_is_nan(self) || f128_neg_of(self) { return f128_text(self) }
        var s = $"+"
        let t:String = f128_text(self)
        s += &t
        return s
    }
    let hex:String { f128_hex(self) }

    // as a whole number: down, up, toward zero, and to the nearest, a
    // half away from zero, as C's
    let floor():Self { f128_whole(self, 1) }
    let ceil():Self { f128_whole(self, 2) }
    let trunc():Self { f128_whole(self, 0) }
    let round():Self { f128_whole(self, 3) }

    let isNaN:bool { f128_exp_of(self) == 0x7fff && f128_frac_of(self) != 0 }
    let isInfinite:bool { f128_exp_of(self) == 0x7fff && f128_frac_of(self) == 0 }
    let isFinite:bool { f128_exp_of(self) != 0x7fff }

    // the nearest f64 and f32: its significand cut to 62 bits, a bit that
    // is lost kept in the last one, and that rounded once, by F(sign,
    // exponent, significand) (#598)
    let f64:f64 {
        let neg = f128_neg_of(self)
        if self.isNaN { return f64.nan }
        if self.isInfinite { return neg ? -f64.infinity : f64.infinity }
        let m:u128 = f128_sig(self)
        if m == 0 { return neg ? -0.0 : 0.0 }
        var e:i64 = f128_pow(self)
        var w:u128 = m
        let top:i64 = f128_top(m)
        if top > 61 {
            let cut:i64 = top - 61
            w = (m >> cut) | ((m & (((1 as u128) << cut) - 1)) != 0 ? 1 : 0)
            e += cut
        }
        let sign:i64 = neg ? -1 : 1
        return f64(sign, e, w as i64)
    }
    let f32:f32 {
        let neg = f128_neg_of(self)
        if self.isNaN { return f32.nan }
        if self.isInfinite { return neg ? -f32.infinity : f32.infinity }
        let m:u128 = f128_sig(self)
        if m == 0 { return neg ? -0.0 : 0.0 }
        var e:i64 = f128_pow(self)
        var w:u128 = m
        let top:i64 = f128_top(m)
        if top > 61 {
            let cut:i64 = top - 61
            w = (m >> cut) | ((m & (((1 as u128) << cut) - 1)) != 0 ? 1 : 0)
            e += cut
        }
        let sign:i64 = neg ? -1 : 1
        return f32(sign, e, w as i64)
    }

    // the nearest integer of the type toward zero, its limit past the
    // type's range (#513); 0 of a NaN
    let i64:i64 {
        if self.isNaN { return 0 }
        let neg = f128_neg_of(self)
        let mag:u128 = self.isInfinite ? ~(0 as u128) : f128_mag(self)
        if neg { return mag >= ((1 as u128) << 63) ? i64.min : 0 - (mag as i64) }
        return mag >= ((1 as u128) << 63) ? i64.max : mag as i64
    }
    let u64:u64 {
        if self.isNaN || f128_neg_of(self) { return 0 }
        let mag:u128 = self.isInfinite ? ~(0 as u128) : f128_mag(self)
        return mag > u64.max as u128 ? u64.max : mag as u64
    }
    let i32:i32 { i32(self.i64) }
    let u32:u32 { u32(self.u64) }
    let i16:i16 { i16(self.i64) }
    let u16:u16 { u16(self.u64) }
    let i8:i8 { i8(self.i64) }
    let u8:u8 { u8(self.u64) }
    let i128:i128 {
        if self.isNaN { return 0 }
        let neg = f128_neg_of(self)
        let mag:u128 = self.isInfinite ? ~(0 as u128) : f128_mag(self)
        if neg { return mag >= ((1 as u128) << 127) ? i128.min : 0 - (mag as i128) }
        return mag >= ((1 as u128) << 127) ? i128.max : mag as i128
    }
    let u128:u128 {
        if self.isNaN || f128_neg_of(self) { return 0 }
        return self.isInfinite ? ~(0 as u128) : f128_mag(self)
    }

    // its text, a String, which print shows and .cstr gives (#506)
    let string:String { f128_text(self) }

    // the same number of the other sign: a zero's and a NaN's too
    static let -(a:Self):Self { (Self){a.lo, a.hi ~ ((1 as u64) << 63)} }

    // the nearest f128 to what it is exactly, a tie to the even one; with
    // an i64, a u64 or an f64 on either side, which is made one first,
    // exactly
    static let +(a:Self, b:Self):Self { f128_add(a, b) }
    static let -(a:Self, b:Self):Self { f128_add(a, (Self){b.lo, b.hi ~ ((1 as u64) << 63)}) }
    static let *(a:Self, b:Self):Self { f128_mul(a, b) }
    static let /(a:Self, b:Self):Self { f128_div(a, b) }
    static let +(a:Self, b:i64):Self { a + f128(b) }
    static let +(a:i64, b:Self):Self { f128(a) + b }
    static let -(a:Self, b:i64):Self { a - f128(b) }
    static let -(a:i64, b:Self):Self { f128(a) - b }
    static let *(a:Self, b:i64):Self { a * f128(b) }
    static let *(a:i64, b:Self):Self { f128(a) * b }
    static let /(a:Self, b:i64):Self { a / f128(b) }
    static let /(a:i64, b:Self):Self { f128(a) / b }
    static let +(a:Self, b:u64):Self { a + f128(b) }
    static let +(a:u64, b:Self):Self { f128(a) + b }
    static let -(a:Self, b:u64):Self { a - f128(b) }
    static let -(a:u64, b:Self):Self { f128(a) - b }
    static let *(a:Self, b:u64):Self { a * f128(b) }
    static let *(a:u64, b:Self):Self { f128(a) * b }
    static let /(a:Self, b:u64):Self { a / f128(b) }
    static let /(a:u64, b:Self):Self { f128(a) / b }
    static let +(a:Self, b:f64):Self { a + f128(b) }
    static let +(a:f64, b:Self):Self { f128(a) + b }
    static let -(a:Self, b:f64):Self { a - f128(b) }
    static let -(a:f64, b:Self):Self { f128(a) - b }
    static let *(a:Self, b:f64):Self { a * f128(b) }
    static let *(a:f64, b:Self):Self { f128(a) * b }
    static let /(a:Self, b:f64):Self { a / f128(b) }
    static let /(a:f64, b:Self):Self { f128(a) / b }
    // a % b, C's fmod, exact (#823): an f128, an i64, a u64 or an f64 on either side
    static let %(a:Self, b:Self):Self { f128_rem(a, b) }
    static let %(a:Self, b:i64):Self { f128_rem(a, f128(b)) }
    static let %(a:i64, b:Self):Self { f128_rem(f128(a), b) }
    static let %(a:Self, b:u64):Self { f128_rem(a, f128(b)) }
    static let %(a:u64, b:Self):Self { f128_rem(f128(a), b) }
    static let %(a:Self, b:f64):Self { f128_rem(a, f128(b)) }
    static let %(a:f64, b:Self):Self { f128_rem(f128(a), b) }
    let sqrt():Self { f128_sqrt(self) }

    // a NaN equals nothing and has no order; -0.0 equals 0.0
    static let ==(a:Self, b:Self):bool { f128_cmp(a, b) == 0 }
    static let !=(a:Self, b:Self):bool { f128_cmp(a, b) != 0 }
    static let <(a:Self, b:Self):bool { f128_cmp(a, b) == -1 }
    static let >(a:Self, b:Self):bool { f128_cmp(a, b) == 1 }
    static let <=(a:Self, b:Self):bool { f128_cmp(a, b) == -1 || f128_cmp(a, b) == 0 }
    static let >=(a:Self, b:Self):bool { f128_cmp(a, b) == 1 || f128_cmp(a, b) == 0 }

    // and with an i64, a u64 or an f64 on either side, which is made one first
    static let ==(a:Self, b:i64):bool { a == f128(b) }
    static let ==(a:i64, b:Self):bool { f128(a) == b }
    static let !=(a:Self, b:i64):bool { a != f128(b) }
    static let !=(a:i64, b:Self):bool { f128(a) != b }
    static let <(a:Self, b:i64):bool { a < f128(b) }
    static let <(a:i64, b:Self):bool { f128(a) < b }
    static let >(a:Self, b:i64):bool { a > f128(b) }
    static let >(a:i64, b:Self):bool { f128(a) > b }
    static let <=(a:Self, b:i64):bool { a <= f128(b) }
    static let <=(a:i64, b:Self):bool { f128(a) <= b }
    static let >=(a:Self, b:i64):bool { a >= f128(b) }
    static let >=(a:i64, b:Self):bool { f128(a) >= b }
    static let ==(a:Self, b:u64):bool { a == f128(b) }
    static let ==(a:u64, b:Self):bool { f128(a) == b }
    static let !=(a:Self, b:u64):bool { a != f128(b) }
    static let !=(a:u64, b:Self):bool { f128(a) != b }
    static let <(a:Self, b:u64):bool { a < f128(b) }
    static let <(a:u64, b:Self):bool { f128(a) < b }
    static let >(a:Self, b:u64):bool { a > f128(b) }
    static let >(a:u64, b:Self):bool { f128(a) > b }
    static let <=(a:Self, b:u64):bool { a <= f128(b) }
    static let <=(a:u64, b:Self):bool { f128(a) <= b }
    static let >=(a:Self, b:u64):bool { a >= f128(b) }
    static let >=(a:u64, b:Self):bool { f128(a) >= b }
    static let ==(a:Self, b:f64):bool { a == f128(b) }
    static let ==(a:f64, b:Self):bool { f128(a) == b }
    static let !=(a:Self, b:f64):bool { a != f128(b) }
    static let !=(a:f64, b:Self):bool { f128(a) != b }
    static let <(a:Self, b:f64):bool { a < f128(b) }
    static let <(a:f64, b:Self):bool { f128(a) < b }
    static let >(a:Self, b:f64):bool { a > f128(b) }
    static let >(a:f64, b:Self):bool { f128(a) > b }
    static let <=(a:Self, b:f64):bool { a <= f128(b) }
    static let <=(a:f64, b:Self):bool { f128(a) <= b }
    static let >=(a:Self, b:f64):bool { a >= f128(b) }
    static let >=(a:f64, b:Self):bool { f128(a) >= b }
}

// ---------- the working number of its functions (#835) ----------

// An f128's functions are reckoned in a number of 256 bits, f128_w: a
// sign, and (hi * 2^128 + lo) * 2^e, the top bit of hi set, or hi 0, a
// zero. It is a plain value, four words and an exponent, with no heap:
// its sum, its product, its quotient and its square root are cut to 256
// bits, not rounded, each within two of its last bit. A function is
// reckoned in it and rounded once, to the nearest f128.
struct f128_w {
    neg: bool
    e: i64
    hi: u128
    lo: u128
}

let f128_w_zero():f128_w { (f128_w){false, 0, 0, 0} }
let f128_w_one():f128_w { (f128_w){false, -255, (1 as u128) << 127, 0} }

// of any 256 bits, its top bit moved up to the top
let f128_w_make(neg:bool, e:i64, hi:u128, lo:u128):f128_w {
    var h:u128 = hi
    var l:u128 = lo
    var x:i64 = e
    if h == 0 {
        if l == 0 { return f128_w_zero() }
        h = l
        l = 0
        x -= 128
    }
    let up:i64 = 127 - f128_top(h)
    if up > 0 {
        h = (h << up) | (l >> (128 - up))
        l = l << up
        x -= up
    }
    return (f128_w){neg, x, h, l}
}

// of a finite f128, and of a whole number: exactly
let f128_w(x:f128):f128_w { f128_w_make(f128_neg_of(x), f128_pow(x), 0, f128_sig(x)) }
let f128_w_of(n:i64):f128_w { f128_w_make(n < 0, 0, 0, n < 0 ? (0 - (n as i128)) as u128 : n as u128) }

// the nearest f128 to it, a tie to the even one
let f128_of_w(a:f128_w):f128 { f128_pack(a.neg, a.e + 128, a.hi, a.lo != 0) }

let f128_w_neg(a:f128_w):f128_w { (f128_w){!a.neg, a.e, a.hi, a.lo} }
let f128_w_abs(a:f128_w):f128_w { (f128_w){false, a.e, a.hi, a.lo} }
// a * 2^k
let f128_w_scale(a:f128_w, k:i64):f128_w { (f128_w){a.neg, a.e + k, a.hi, a.lo} }

// a * b: the 512 bits of the product, its top 256 kept
let f128_w_mul(a:f128_w, b:f128_w):f128_w {
    if a.hi == 0 || b.hi == 0 { return f128_w_zero() }
    let x:[u64](4) = [a.lo as u64, (a.lo >> 64) as u64, a.hi as u64, (a.hi >> 64) as u64]
    let y:[u64](4) = [b.lo as u64, (b.lo >> 64) as u64, b.hi as u64, (b.hi >> 64) as u64]
    var p:[u64](8) = [0, 0, 0, 0, 0, 0, 0, 0]
    for i in 0..<4 {
        var carry:u128 = 0
        for j in 0..<4 {
            let t:u128 = (x[i] as u128) * (y[j] as u128) + (p[i + j] as u128) + carry
            p[i + j] = t as u64
            carry = t >> 64
        }
        p[i + 4] = carry as u64
    }
    var h:u128 = ((p[7] as u128) << 64) | (p[6] as u128)
    var l:u128 = ((p[5] as u128) << 64) | (p[4] as u128)
    var e:i64 = a.e + b.e + 256
    if (h >> 127) == 0 {
        h = (h << 1) | (l >> 127)
        l = (l << 1) | ((p[3] >> 63) as u128)
        e -= 1
    }
    return (f128_w){a.neg != b.neg, e, h, l}
}

// a + b: the lesser moved down to the greater, what falls below it lost
let f128_w_add(a:f128_w, b:f128_w):f128_w {
    if a.hi == 0 { return b }
    if b.hi == 0 { return a }
    var x = a
    var y = b
    if a.e < b.e || (a.e == b.e && (a.hi < b.hi || (a.hi == b.hi && a.lo < b.lo))) {
        x = b
        y = a
    }
    let d:i64 = x.e - y.e
    if d >= 256 { return x }
    var yh:u128 = y.hi
    var yl:u128 = y.lo
    if d >= 128 {
        yl = d == 128 ? yh : yh >> (d - 128)
        yh = 0
    } else if d > 0 {
        yl = (yl >> d) | (yh << (128 - d))
        yh = yh >> d
    }
    if x.neg == y.neg {
        var l:u128 = x.lo + yl
        let s:u128 = x.hi + yh
        var h:u128 = s + (l < x.lo ? 1 : 0)
        if s < x.hi || h < s {                           // a bit above the top: all move down one
            l = (l >> 1) | (h << 127)
            h = (h >> 1) | ((1 as u128) << 127)
            return (f128_w){x.neg, x.e + 1, h, l}
        }
        return (f128_w){x.neg, x.e, h, l}
    }
    let l:u128 = x.lo - yl
    let h:u128 = x.hi - yh - (x.lo < yl ? 1 : 0)
    return f128_w_make(x.neg, x.e, h, l)
}
let f128_w_sub(a:f128_w, b:f128_w):f128_w { f128_w_add(a, f128_w_neg(b)) }

// a / n, n a whole number from 1 to 2^32: a long division, a word at a
// time, of five words
let f128_w_over(a:f128_w, n:u64):f128_w {
    if a.hi == 0 || n == 1 { return a }
    let d:u128 = n as u128
    let x:[u64](5) = [0, a.lo as u64, (a.lo >> 64) as u64, a.hi as u64, (a.hi >> 64) as u64]
    var q:[u64](5) = [0, 0, 0, 0, 0]
    var r:u128 = 0
    var i:i64 = 4
    while i >= 0 {
        let t:u128 = (r << 64) | (x[i] as u128)
        q[i] = (t / d) as u64
        r = t % d
        i -= 1
    }
    var h:u128 = ((q[4] as u128) << 64) | (q[3] as u128)
    var l:u128 = ((q[2] as u128) << 64) | (q[1] as u128)
    let up:i64 = 127 - f128_top(h)                      // 1 to 32, n being 2 and more
    h = (h << up) | (l >> (128 - up))
    l = (l << up) | ((q[0] as u128) >> (64 - up))
    return (f128_w){a.neg, a.e - up, h, l}
}

// a / b, b no 0: one over b's 256 bits, first of f128's division, 112
// bits, then by Newton's step twice, r(2 - br), and a times it
let f128_w_div(a:f128_w, b:f128_w):f128_w {
    if a.hi == 0 { return a }
    let d:f128_w = (f128_w){false, -256, b.hi, b.lo}    // b's bits as a number from 1/2 to 1
    var r = f128_w(f128_div(f128(1 as i64), f128_pack(false, -128, b.hi, b.lo != 0)))
    let two = f128_w_of(2)
    r = f128_w_mul(r, f128_w_sub(two, f128_w_mul(d, r)))
    r = f128_w_mul(r, f128_w_sub(two, f128_w_mul(d, r)))
    let q = f128_w_mul((f128_w){false, a.e - b.e - 256, a.hi, a.lo}, r)
    return (f128_w){a.neg != b.neg, q.e, q.hi, q.lo}
}

// the square root of a, which is above 0: one over the root of its
// bits, first of f128's root, then by Newton's step twice, y(3 - ay²)/2,
// and a times it
let f128_w_sqrt(a:f128_w):f128_w {
    if a.hi == 0 { return a }
    let odd:i64 = a.e & 1                               // the bits as a number from 1/4 to 1, the power of 2 left even
    let d:f128_w = (f128_w){false, -256 - odd, a.hi, a.lo}
    var y = f128_w(f128_div(f128(1 as i64), f128_sqrt(f128_pack(false, -128 - odd, a.hi, a.lo != 0))))
    let three = f128_w_of(3)
    y = f128_w_scale(f128_w_mul(y, f128_w_sub(three, f128_w_mul(d, f128_w_mul(y, y)))), -1)
    y = f128_w_scale(f128_w_mul(y, f128_w_sub(three, f128_w_mul(d, f128_w_mul(y, y)))), -1)
    return f128_w_scale(f128_w_mul(d, y), (a.e + 256 + odd) / 2)
}

// the whole number nearest a, which is below 2^62 in magnitude
let f128_w_near(a:f128_w):i64 {
    let s:i64 = 0 - a.e                                 // the bits below the point
    if a.hi == 0 || s > 256 { return 0 }
    var n:i64 = 1
    if s < 256 { n = ((a.hi >> (s - 128)) + ((a.hi >> (s - 129)) & 1)) as i64 }
    return a.neg ? 0 - n : n
}

// a number above 0 of its four words, the top one first, times 2^e
let f128_w_bits(e:i64, a:u64, b:u64, c:u64, d:u64):f128_w {
    (f128_w){false, e, ((a as u128) << 64) | (b as u128), ((c as u128) << 64) | (d as u128)}
}

// log(2), in two: its top 192 bits, of which a whole number of 60 bits
// times it is exact, and what is left of it; and 1 / log(2) and log(10)
let f128_w_ln2a():f128_w { f128_w_bits(-256, 0xB17217F7D1CF79AB, 0xC9E3B39803F2F6AF, 0x40F343267298B62D, 0x0000000000000000) }
let f128_w_ln2b():f128_w { f128_w_bits(-448, 0x8A0D175B8BAAFA2B, 0xE7B876206DEBAC98, 0x559552FB4AFA1B10, 0xED2EAE35C1382144) }
let f128_w_inv_ln2():f128_w { f128_w_bits(-255, 0xB8AA3B295C17F0BB, 0xBE87FED0691D3E88, 0x0000000000000000, 0x0000000000000000) }
let f128_w_ln10():f128_w { f128_w_bits(-254, 0x935D8DDDAAA8AC16, 0xEA56D62B82D30A28, 0xE28FECF9DA5DF90E, 0x83C61E8201F02D72) }

// k * log(2), k below 2^60 in magnitude
let f128_w_ln2_times(k:i64):f128_w {
    let n = f128_w_of(k)
    return f128_w_add(f128_w_mul(f128_w_ln2a(), n), f128_w_mul(f128_w_ln2b(), n))
}

// e to the x less 1 by its series, x + x²/2 + x³/6 + ..., x below a
// quarter in magnitude: a small x keeps its bits
let f128_w_expm1_series(x:f128_w):f128_w {
    if x.hi == 0 { return x }
    var sum = x
    var term = x
    var n:u64 = 2
    while true {
        term = f128_w_over(f128_w_mul(term, x), n)
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        n += 1
    }
    return sum
}

// e to the x, x below 2^60 in magnitude: x less the whole of log(2)s
// in it, k, is r, of magnitude 0.35 and less; u is e to r / 256 less 1,
// by the series, and u(2 + u), e to twice as much less 1, eight times,
// so that the 1 takes no bits of it; and (1 + u) * 2^k
let f128_w_exp(x:f128_w):f128_w {
    if x.hi == 0 { return f128_w_one() }
    let k:i64 = f128_w_near(f128_w_mul(x, f128_w_inv_ln2()))
    var r = x
    if k != 0 {
        let n = f128_w_of(k)
        r = f128_w_sub(f128_w_sub(x, f128_w_mul(f128_w_ln2a(), n)), f128_w_mul(f128_w_ln2b(), n))
    }
    var u = f128_w_expm1_series(f128_w_scale(r, -8))
    let two = f128_w_of(2)
    for i in 0..<8 { u = f128_w_mul(u, f128_w_add(two, u)) }
    return f128_w_scale(f128_w_add(f128_w_one(), u), k)
}

// e to the x less 1: of the series below a quarter, else of e to the x
let f128_w_expm1(x:f128_w):f128_w {
    if x.hi == 0 || x.e + 256 <= -2 { return f128_w_expm1_series(x) }
    return f128_w_sub(f128_w_exp(x), f128_w_one())
}

// twice atanh(s), 2(s + s³/3 + s⁵/5 + ...), s below 0.18 in magnitude:
// the logarithm of (1 + s) / (1 - s)
let f128_w_atanh2(s:f128_w):f128_w {
    if s.hi == 0 { return s }
    let s2 = f128_w_mul(s, s)
    var sum = s
    var power = s
    var n:u64 = 3
    while true {
        power = f128_w_mul(power, s2)
        let term = f128_w_over(power, n)
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        n += 2
    }
    return f128_w_scale(sum, 1)
}

// the logarithm of x, which is above 0: x is f * 2^k, f from the root
// of a half to the root of 2, and log(f) is twice atanh of (f - 1) /
// (f + 1), f - 1 exact where x is
let f128_w_log(x:f128_w):f128_w {
    var k:i64 = x.e + 256
    var f:f128_w = (f128_w){false, -256, x.hi, x.lo}
    let half:u64 = 0xB504F333F9DE6484                   // the root of a half's top 64 bits
    if ((x.hi >> 64) as u64) < half {
        f.e = -255
        k -= 1
    }
    let one = f128_w_one()
    let r = f128_w_atanh2(f128_w_div(f128_w_sub(f, one), f128_w_add(f, one)))
    return k == 0 ? r : f128_w_add(r, f128_w_ln2_times(k))
}

// the logarithm of 1 + t, t above -1: below a quarter of t / (2 + t),
// so that a small t keeps its bits; else of 1 + t
let f128_w_log1p(t:f128_w):f128_w {
    if t.hi == 0 { return t }
    if t.e + 256 > -2 { return f128_w_log(f128_w_add(f128_w_one(), t)) }
    return f128_w_atanh2(f128_w_div(t, f128_w_add(f128_w_of(2), t)))
}

// ---------- its functions (#835) ----------

// The functions of the mathematics of an f128, with no import: each is
// reckoned in the working number, to 250 bits and more, and rounded
// once. So a result is the nearest f128 to what it is exactly, but
// where that lies within 2^-120 of the middle of two f128s, where it
// is one of the two. They were BigFloat's, with #import <BigNum>, to
// 180 bits (#815, #823). The sines and their inverses are that still.

// the power of 2 of x's top bit: x, finite and no 0, is 2 to it and more
let f128_w_high(x:f128):i64 { f128_parts(x).pow + 112 }
// |x|, and -x
let f128_w_size(x:f128):f128 { (f128){x.lo, x.hi & 0x7fffffffffffffff} }
let f128_w_flip(x:f128):f128 { (f128){x.lo, x.hi ~ ((1 as u64) << 63)} }
// 1, 0 or -1 as |x| is above, at or below 1
let f128_w_beside_one(x:f128):i64 { f128_cmp(f128_w_size(x), f128(1 as i64)) }
// whether y, a whole number, is odd
let f128_w_odd(y:f128):bool {
    let q:i64 = f128_pow(y)
    return q <= 0 && q > -113 && ((f128_sig(y) >> (0 - q)) & 1) == 1
}

// e to the x: past 2^15 an infinity, and 0 below
let exp(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128_a_zero(false) : x }
    if f128_is_zero(x) { return f128(1 as i64) }
    if f128_w_high(x) > 15 { return f128_neg_of(x) ? f128_a_zero(false) : f128_an_inf(false) }
    return f128_of_w(f128_w_exp(f128_w(x)))
}
// the natural logarithm: of a 0 -inf, and of a number below 0 a NaN
let log(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return f128_an_inf(true) }
    if f128_neg_of(x) { return f128_a_nan() }
    if f128_is_inf(x) { return x }
    return f128_of_w(f128_w_log(f128_w(x)))
}
// e to the x less 1, right where x is small; of -inf it is -1
let expm1(x:f128):f128 {
    if f128_is_nan(x) || f128_is_zero(x) { return x }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128(-1 as i64) : x }
    if f128_w_high(x) > 15 { return f128_neg_of(x) ? f128(-1 as i64) : f128_an_inf(false) }
    return f128_of_w(f128_w_expm1(f128_w(x)))
}
// log(1 + x), right where x is small: of -1 it is -inf, and below it a NaN
let log1p(x:f128):f128 {
    if f128_is_nan(x) || f128_is_zero(x) { return x }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128_a_nan() : x }
    let c:i64 = f128_cmp(x, f128(-1 as i64))
    if c < 0 { return f128_a_nan() }
    if c == 0 { return f128_an_inf(true) }
    return f128_of_w(f128_w_log1p(f128_w(x)))
}
// the logarithm of base 2, log(x) / log(2); of a power of 2 its exponent,
// exactly
let log2(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) || f128_is_zero(x) || f128_neg_of(x) { return log(x) }
    if x.significand == 1 { return f128(x.exponent) }
    return f128_of_w(f128_w_div(f128_w_log(f128_w(x)), f128_w_add(f128_w_ln2a(), f128_w_ln2b())))
}
// the logarithm of base 10, log(x) / log(10)
let log10(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) || f128_is_zero(x) || f128_neg_of(x) { return log(x) }
    return f128_of_w(f128_w_div(f128_w_log(f128_w(x)), f128_w_ln10()))
}
// the cube root, e to a third of log|x|, with x's sign; of a zero, an
// infinity and a NaN itself
let cbrt(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) || f128_is_zero(x) { return x }
    let r = f128_w_exp(f128_w_over(f128_w_log(f128_w_abs(f128_w(x))), 3))
    return f128_of_w((f128_w){f128_neg_of(x), r.e, r.hi, r.lo})
}

// sinh, cosh and tanh, of e to the |x|; below a quarter sinh is of e to
// the x less 1, and tanh always, so that a small x keeps its bits
let sinh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_inf(x) || f128_is_zero(x) { return x }
    if f128_w_high(x) > 15 { return f128_an_inf(f128_neg_of(x)) }
    let a = f128_w_abs(f128_w(x))
    var r = f128_w_zero()
    if a.e + 256 > -2 {
        let e = f128_w_exp(a)
        r = f128_w_sub(e, f128_w_div(f128_w_one(), e))
    } else {
        let t = f128_w_expm1(a)                         // e^a - 1/e^a is t + t / (t + 1)
        r = f128_w_add(t, f128_w_div(t, f128_w_add(t, f128_w_one())))
    }
    return f128_of_w((f128_w){f128_neg_of(x), r.e - 1, r.hi, r.lo})
}
let cosh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_inf(x) { return f128_an_inf(false) }
    if f128_is_zero(x) { return f128(1 as i64) }
    if f128_w_high(x) > 15 { return f128_an_inf(false) }
    let e = f128_w_exp(f128_w_abs(f128_w(x)))
    return f128_of_w(f128_w_scale(f128_w_add(e, f128_w_div(f128_w_one(), e)), -1))
}
let tanh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    let neg = f128_neg_of(x)
    if f128_is_inf(x) || f128_w_high(x) > 8 { return f128(neg ? -1 as i64 : 1 as i64) }
    let t = f128_w_expm1(f128_w_scale(f128_w_abs(f128_w(x)), 1))   // (e^2a - 1) / (e^2a + 1)
    let r = f128_w_div(t, f128_w_add(t, f128_w_of(2)))
    return f128_of_w((f128_w){neg, r.e, r.hi, r.lo})
}
// their inverses, each a log1p: asinh of any x, acosh of 1 and more,
// atanh from -1 to 1, where it is an infinity
let asinh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_inf(x) || f128_is_zero(x) { return x }
    let a = f128_w_abs(f128_w(x))
    let one = f128_w_one()
    let a2 = f128_w_mul(a, a)                           // log(a + sqrt(a² + 1)) is log1p(a + a² / (1 + sqrt(a² + 1)))
    let r = f128_w_log1p(f128_w_add(a, f128_w_div(a2, f128_w_add(one, f128_w_sqrt(f128_w_add(one, a2))))))
    return f128_of_w((f128_w){f128_neg_of(x), r.e, r.hi, r.lo})
}
let acosh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    let c:i64 = f128_cmp(x, f128(1 as i64))
    if c < 0 { return f128_a_nan() }
    if c == 0 { return f128_a_zero(false) }
    if f128_is_inf(x) { return x }
    let d = f128_w_sub(f128_w(x), f128_w_one())         // log(x + sqrt(x² - 1)) is log1p(d + sqrt(d(d + 2))), d = x - 1
    return f128_of_w(f128_w_log1p(f128_w_add(d, f128_w_sqrt(f128_w_mul(d, f128_w_add(d, f128_w_of(2)))))))
}
let atanh(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    let c:i64 = f128_w_beside_one(x)
    if c > 0 { return f128_a_nan() }
    if c == 0 { return f128_an_inf(f128_neg_of(x)) }
    let a = f128_w_abs(f128_w(x))                       // half of log1p(2a / (1 - a))
    let r = f128_w_log1p(f128_w_div(f128_w_scale(a, 1), f128_w_sub(f128_w_one(), a)))
    return f128_of_w((f128_w){f128_neg_of(x), r.e - 1, r.hi, r.lo})
}

// the f128 nearest m * 2^e, m above 0, a tie to the even one: m's top
// 120 bits, and whether a bit below them is set
let f128_of_big(m:lent BigInt, e:i64):f128 {
    let n:i64 = f128_bitlen(m)
    if n <= 120 { return f128_pack(false, e, f128_low(m), false) }
    let top = m >> (n - 120)
    let sticky = !(m - (top << (n - 120))).isZero
    return f128_pack(false, e + n - 120, f128_low(top), sticky)
}

// x to a whole n, of 64 or less in magnitude, the nearest f128 always
// (#823): the significand to the power, whole, a BigInt, and for an n
// below 0 one over it, to 130 bits and one below them that says whether
// anything is left. So x ** 2 is x * x and x ** -1 is 1 / x, to the
// last bit
let f128_whole_power(x:f128, n:i64):f128 {
    let k:i64 = n < 0 ? 0 - n : n
    let p = BigInt(x.significand) ** k
    let e:i64 = x.exponent * k
    var r = f128_a_zero(false)
    if n > 0 {
        r = f128_of_big(p, e)
    } else {
        let up:i64 = f128_bitlen(p) + 130
        let one = BigInt(1) << up
        let q = one / p
        if (one - q * p).isZero {
            r = f128_of_big(q, 0 - e - up)
        } else {
            r = f128_of_big((q << 1) + 1, 0 - e - up - 1)
        }
    }
    return f128_neg_of(x) && (k & 1) == 1 ? f128_w_flip(r) : r
}

// x to the y, x above 0 and neither a 0 nor an infinity: e to the y log(x)
let f128_w_power(x:f128, y:f128):f128 {
    let z = f128_w_mul(f128_w(y), f128_w_log(f128_w(x)))
    if z.hi == 0 { return f128(1 as i64) }
    if z.e + 256 > 15 { return z.neg ? f128_a_zero(false) : f128_an_inf(false) }
    return f128_of_w(f128_w_exp(z))
}
// x to the y: to a whole y of 64 or less the nearest always; of a
// negative x and a whole y it is of |x|, with the sign where y is odd,
// and of one not whole a NaN; anything to the 0 is 1, but a NaN
let pow(x:f128, y:f128):f128 {
    if f128_is_nan(x) || f128_is_nan(y) { return f128_a_nan() }
    if f128_is_zero(y) { return f128(1 as i64) }
    let down = f128_neg_of(y)
    if f128_is_inf(x) {
        if f128_neg_of(x) { return f128_a_nan() }
        return down ? f128_a_zero(false) : x
    }
    if f128_is_zero(x) { return down ? f128_an_inf(false) : f128_a_zero(false) }
    if f128_is_inf(y) {
        if f128_neg_of(x) { return f128_a_nan() }
        let c:i64 = f128_w_beside_one(x)
        if c == 0 { return x }
        return (c > 0) != down ? f128_an_inf(false) : f128_a_zero(false)
    }
    let whole = f128_cmp(y, f128_whole(y, 0)) == 0
    if whole && f128_cmp(f128_w_size(y), f128(64 as i64)) <= 0 { return f128_whole_power(x, y.i64) }
    if !f128_neg_of(x) { return f128_w_power(x, y) }
    if !whole { return f128_a_nan() }
    let r = f128_w_power(f128_w_size(x), y)
    return f128_w_odd(y) ? f128_w_flip(r) : r
}

// the square root of x² + y², the nearest always, with no overflow
let hypot(x:f128, y:f128):f128 { f128_hypot(x, y) }

extend f128 {
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let expm1():Self { expm1(self) }
    let log1p():Self { log1p(self) }
    let log2():Self { log2(self) }
    let log10():Self { log10(self) }
    let cbrt():Self { cbrt(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let pow(y:Self):Self { pow(self, y) }
    let hypot(y:Self):Self { hypot(self, y) }

    // x ** y, pow's (#823): an f128, an i64, a u64 or an f64 on either side
    static let **(a:Self, b:Self):Self { pow(a, b) }
    static let **(a:Self, b:i64):Self { pow(a, f128(b)) }
    static let **(a:i64, b:Self):Self { pow(f128(a), b) }
    static let **(a:Self, b:u64):Self { pow(a, f128(b)) }
    static let **(a:u64, b:Self):Self { pow(f128(a), b) }
    static let **(a:Self, b:f64):Self { pow(a, f128(b)) }
    static let **(a:f64, b:Self):Self { pow(f128(a), b) }
}

// ---------- a complex number of two f128s (#832) ----------

// cf128 is a complex number of two f128s, complexFloat128 by its long
// name, as math's cf64 is of two f64s: a program that names it has it
// with no import, as it has f128. Its makers, + - * /, conj, norm, abs,
// its text and x.i of an f128 are here; its functions, exp, log, the
// sines and pow, and what turns it into a cf64 or a CBF, come with
// #import <BigNum>, as f128's functions do: a module of the prelude is
// built without math, so nothing here names a cf64.
//
//     let z = cf128(1.5, 0.1)                     // each literal an f128, exactly
//     println(z * z, " ", abs(cf128(3, 4)), " ", z.conj())
struct cf128 {
    real: f128
    imag: f128
}
typealias complexFloat128 = cf128

let cf128(real:f128, imag:f128):cf128 { (cf128){real, imag} }
let cf128(real:f128):cf128 { (cf128){real, (f128){0, 0}} }
let cf128(real:f64, imag:f64):cf128 { (cf128){f128(real), f128(imag)} }
let cf128(real:f64):cf128 { (cf128){f128(real), (f128){0, 0}} }
let cf128(real:i64, imag:i64):cf128 { (cf128){f128(real), f128(imag)} }
let cf128(real:i64):cf128 { (cf128){f128(real), (f128){0, 0}} }

// the square root of x² + y², the nearest f128: the two squares' sum
// whole, a BigInt, and its integer root of 116 bits and more, with
// whether anything is left; of an infinity an infinity, whatever the
// other is. Where the two are 2^120 apart and more it is the greater
// one's magnitude
let f128_hypot(x:f128, y:f128):f128 {
    if f128_is_inf(x) || f128_is_inf(y) { return f128_an_inf(false) }
    if f128_is_nan(x) || f128_is_nan(y) { return f128_a_nan() }
    let ax:f128 = {x.lo, x.hi & 0x7fffffffffffffff}
    let ay:f128 = {y.lo, y.hi & 0x7fffffffffffffff}
    if f128_is_zero(x) { return ay }
    if f128_is_zero(y) { return ax }
    let a = f128_parts(x)
    let b = f128_parts(y)
    if a.pow - b.pow > 120 { return ax }
    if b.pow - a.pow > 120 { return ay }
    let low:i64 = a.pow < b.pow ? a.pow : b.pow
    let ma = BigInt(a.sig as i128) << (a.pow - low)
    let mb = BigInt(b.sig as i128) << (b.pow - low)
    var s = ma * ma + mb * mb
    var e:i64 = 2 * low
    var sticky = false
    let bits:i64 = f128_bitlen(s)
    if bits > 240 {                                      // its root past 120 bits: the low ones dropped, an even count
        var down:i64 = bits - 240
        if (down & 1) != 0 { down += 1 }
        sticky = !(s & ((BigInt(1) << down) - 1)).isZero
        s = s >> down
        e += down
    } else if bits < 232 {                               // a root of 116 bits at least
        var up:i64 = 232 - bits
        if (up & 1) != 0 { up += 1 }
        s = s << up
        e -= up
    }
    let r = s.isqrt()
    if r * r != s { sticky = true }
    return f128_pack(false, e / 2, f128_low(r), sticky)
}

// ---------- its text ----------

// its parts' texts joined: the imaginary part's sign joins the two, and
// a + is written before one that has none, a nan's
let cf128_text(real:cstr, imag:cstr):String {
    var s = $"("
    s += real
    if imag[0] != '+' as u8 && imag[0] != '-' as u8 { s += "+" }
    s += imag
    s += ".i)"
    return s
}

// The reader of a complex number's text, as math's is of a cf64's: a
// module of the prelude is built without math, so it is written again
// here, of floats alone.

// past the spaces at text[at]
let cf128_spaces(text:cstr, at:i64):i64 {
    var i:i64 = at
    while text[i] == ' ' as u8 || (text[i] >= 9 && text[i] <= 13) { i += 1 }
    return i
}

// whether the word, of small letters, is at text[at], in either case
// where loose is true
let cf128_word(text:cstr, at:i64, word:cstr, loose:bool):bool {
    var i:i64 = 0
    while word[i] != 0 {
        if text[at + i] != word[i] && !(loose && text[at + i] == word[i] - 32) { return false }
        i += 1
    }
    return true
}

let cf128_digit(c:u8, hex:bool):bool {
    if c >= '0' as u8 && c <= '9' as u8 { return true }
    return hex && ((c >= 'a' as u8 && c <= 'f' as u8) || (c >= 'A' as u8 && c <= 'F' as u8))
}

// where the float at text[at] ends: a sign, then inf, infinity or nan,
// or 0x and hex digits with a point and a p exponent, or digits with a
// point and an e exponent; -1 where none is
let cf128_float(text:cstr, at:i64):i64 {
    var i:i64 = at
    if text[i] == '+' as u8 || text[i] == '-' as u8 { i += 1 }
    if cf128_word(text, i, "infinity", true) { return i + 8 }
    if cf128_word(text, i, "inf", true) { return i + 3 }
    if cf128_word(text, i, "nan", true) { return i + 3 }
    var hex = false
    if text[i] == '0' as u8 && (text[i + 1] == 'x' as u8 || text[i + 1] == 'X' as u8) {
        if cf128_digit(text[i + 2], true) || (text[i + 2] == '.' as u8 && cf128_digit(text[i + 3], true)) {
            hex = true
            i += 2
        }
    }
    var digits:i64 = 0
    while cf128_digit(text[i], hex) {
        i += 1
        digits += 1
    }
    if text[i] == '.' as u8 {
        var j:i64 = i + 1
        while cf128_digit(text[j], hex) { j += 1 }
        if digits + j - i - 1 > 0 {
            digits += j - i - 1
            i = j
        }
    }
    if digits == 0 { return -1 }
    let mark:u8 = hex ? 'p' as u8 : 'e' as u8
    if text[i] == mark || text[i] == mark - 32 {
        var j:i64 = i + 1
        if text[j] == '+' as u8 || text[j] == '-' as u8 { j += 1 }
        if text[j] >= '0' as u8 && text[j] <= '9' as u8 {
            while text[j] >= '0' as u8 && text[j] <= '9' as u8 { j += 1 }
            i = j
        }
    }
    return i
}

// past the .i at text[at], or -1 where none is; the point may be the
// number's own, which ends before at, as in 2.i
let cf128_mark(text:cstr, at:i64):i64 {
    if text[at] == '.' as u8 && text[at + 1] == 'i' as u8 { return at + 2 }
    if text[at] == 'i' as u8 && text[at - 1] == '.' as u8 { return at + 1 }
    return -1
}

// where the parts of the text begin, -1 for one left out, whether the
// sign that joins them is a -, and where the text ends, -1 of none
struct cf128_layout {
    real: i64
    imag: i64
    negative: bool
    end: i64
}

let cf128_body(text:cstr, at:i64):cf128_layout {
    let a = cf128_float(text, at)
    if a < 0 { return (cf128_layout){-1, -1, false, -1} }
    let alone = cf128_mark(text, a)
    if alone >= 0 { return (cf128_layout){-1, at, false, alone} }
    let sign:i64 = cf128_spaces(text, a)
    if text[sign] != '+' as u8 && text[sign] != '-' as u8 { return (cf128_layout){at, -1, false, a} }
    let second:i64 = cf128_spaces(text, sign + 1)
    if text[second] == '+' as u8 || text[second] == '-' as u8 { return (cf128_layout){-1, -1, false, -1} }
    let b = cf128_float(text, second)
    if b < 0 { return (cf128_layout){-1, -1, false, -1} }
    let both = cf128_mark(text, b)
    if both < 0 { return (cf128_layout){-1, -1, false, -1} }
    return (cf128_layout){at, second, text[sign] == '-' as u8, both}
}

// all of the text: (1.5-2.0.i), with its parentheses or with none, a
// part alone, 1.5 or 2.0.i, or the text of a struct of the parts,
// {real: 1.5, imag: -2.0}; spaces may come first and last, inside the
// parentheses and the braces, and about the sign that joins the parts
let cf128_layout(text:cstr):cf128_layout {
    var i:i64 = cf128_spaces(text, 0)
    if text[i] == '{' as u8 {
        i = cf128_spaces(text, i + 1)
        if !cf128_word(text, i, "real", false) { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i + 4)
        if text[i] != ':' as u8 { return (cf128_layout){-1, -1, false, -1} }
        let real:i64 = cf128_spaces(text, i + 1)
        i = cf128_float(text, real)
        if i < 0 { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i)
        if text[i] != ',' as u8 { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i + 1)
        if !cf128_word(text, i, "imag", false) { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i + 4)
        if text[i] != ':' as u8 { return (cf128_layout){-1, -1, false, -1} }
        let imag:i64 = cf128_spaces(text, i + 1)
        i = cf128_float(text, imag)
        if i < 0 { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i)
        if text[i] != '}' as u8 { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i + 1)
        if text[i] != 0 { return (cf128_layout){-1, -1, false, -1} }
        return (cf128_layout){real, imag, false, i}
    }
    var open = false
    if text[i] == '(' as u8 {
        open = true
        i = cf128_spaces(text, i + 1)
    }
    let at = cf128_body(text, i)
    if at.end < 0 { return (cf128_layout){-1, -1, false, -1} }
    i = cf128_spaces(text, at.end)
    if open {
        if text[i] != ')' as u8 { return (cf128_layout){-1, -1, false, -1} }
        i = cf128_spaces(text, i + 1)
    }
    if text[i] != 0 { return (cf128_layout){-1, -1, false, -1} }
    return (cf128_layout){at.real, at.imag, at.negative, i}
}

// the part that begins at text[at], an f128: its float's text alone,
// read as f128(text) reads it
let cf128_part(text:cstr, at:i64):f128 {
    let end:i64 = cf128_float(text, at)
    var s = $""
    var i:i64 = at
    while i < end {
        s += text[i] as u32
        i += 1
    }
    return f128_read(s.cstr)
}

// a cf128 of its text: cf128(z.dec), cf128(z.hex) and cf128 of what
// print writes, z.cstr, are z, the sign of a zero too; a part left out
// is 0. Text that is no complex number is a NaN in both parts
let cf128(text:cstr):cf128 {
    let at = cf128_layout(text)
    if at.end < 0 { return (cf128){f128_a_nan(), f128_a_nan()} }
    var z = (cf128){(f128){0, 0}, (f128){0, 0}}
    if at.real >= 0 { z.real = cf128_part(text, at.real) }
    if at.imag >= 0 {
        let v = cf128_part(text, at.imag)
        z.imag = at.negative ? (f128){v.lo, v.hi ~ ((1 as u64) << 63)} : v
    }
    return z
}
let cf128(text:const String^):cf128 { cf128(text^.cstr) }

// ---------- its arithmetic ----------

// a / b by Smith's algorithm, as a cf64's: the ratio of b's parts, so
// that b's norm, which may be past the range, is not asked. By 0 each
// part is an f128's quotient by 0, an infinity or a NaN, and by an
// infinity it is 0, where a is finite
let cf128_quotient(a:cf128, b:cf128):cf128 {
    if f128_is_zero(b.real) && f128_is_zero(b.imag) { return (cf128){a.real / b.real, a.imag / b.real} }
    if f128_is_inf(b.real) || f128_is_inf(b.imag) {
        if !a.real.isFinite || !a.imag.isFinite { return (cf128){f128_a_nan(), f128_a_nan()} }
        let zero:f128 = {0, 0}
        let c:f128 = f128_is_inf(b.real) ? f128(b.real.sign) : zero
        let d:f128 = f128_is_inf(b.imag) ? f128(b.imag.sign) : zero
        return (cf128){zero * (a.real * c + a.imag * d), zero * (a.imag * c - a.real * d)}
    }
    if b.real.abs >= b.imag.abs {
        let r = b.imag / b.real
        let d = b.real + b.imag * r
        return (cf128){(a.real + a.imag * r) / d, (a.imag - a.real * r) / d}
    }
    let r = b.real / b.imag
    let d = b.imag + b.real * r
    return (cf128){(a.real * r + a.imag) / d, (a.imag * r - a.real) / d}
}

extend cf128 {
    // each part an f128's, rounded as it is: a cf128, an f128, an i64 or
    // an f64 on either side
    static let +(a:Self, b:Self):Self { (Self){a.real + b.real, a.imag + b.imag} }
    static let +(a:Self, b:f128):Self { (Self){a.real + b, a.imag} }
    static let +(a:f128, b:Self):Self { (Self){a + b.real, b.imag} }
    static let -(a:Self, b:Self):Self { (Self){a.real - b.real, a.imag - b.imag} }
    static let -(a:Self, b:f128):Self { (Self){a.real - b, a.imag} }
    static let -(a:f128, b:Self):Self { (Self){a - b.real, -b.imag} }
    static let -(a:Self):Self { (Self){-a.real, -a.imag} }
    static let *(a:Self, b:Self):Self {
        (Self){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real}
    }
    static let *(a:Self, b:f128):Self { (Self){a.real * b, a.imag * b} }
    static let *(a:f128, b:Self):Self { (Self){a * b.real, a * b.imag} }
    static let /(a:Self, b:Self):Self { cf128_quotient(a, b) }
    static let /(a:Self, b:f128):Self { (Self){a.real / b, a.imag / b} }
    static let /(a:f128, b:Self):Self { cf128_quotient((Self){a, (f128){0, 0}}, b) }

    static let +(a:Self, b:i64):Self { a + f128(b) }
    static let +(a:i64, b:Self):Self { f128(a) + b }
    static let -(a:Self, b:i64):Self { a - f128(b) }
    static let -(a:i64, b:Self):Self { f128(a) - b }
    static let *(a:Self, b:i64):Self { a * f128(b) }
    static let *(a:i64, b:Self):Self { f128(a) * b }
    static let /(a:Self, b:i64):Self { a / f128(b) }
    static let /(a:i64, b:Self):Self { f128(a) / b }
    static let +(a:Self, b:f64):Self { a + f128(b) }
    static let +(a:f64, b:Self):Self { f128(a) + b }
    static let -(a:Self, b:f64):Self { a - f128(b) }
    static let -(a:f64, b:Self):Self { f128(a) - b }
    static let *(a:Self, b:f64):Self { a * f128(b) }
    static let *(a:f64, b:Self):Self { f128(a) * b }
    static let /(a:Self, b:f64):Self { a / f128(b) }
    static let /(a:f64, b:Self):Self { f128(a) / b }

    // a part that is a NaN equals nothing, as an f128's
    static let ==(a:Self, b:Self):bool { a.real == b.real && a.imag == b.imag }
    static let !=(a:Self, b:Self):bool { !(a == b) }
}

// the conjugate; the norm, real² + imag²; and the magnitude, the nearest
// f128 to it, with no overflow where the norm has one
let conj(z:cf128):cf128 { (cf128){z.real, -z.imag} }
let norm(z:cf128):f128 { z.real * z.real + z.imag * z.imag }
let abs(z:cf128):f128 { f128_hypot(z.real, z.imag) }

extend cf128 {
    let conj():Self { conj(self) }
    let norm():f128 { norm(self) }
    let abs():f128 { abs(self) }
    let i:Self { (Self){-self.imag, self.real} }          // z times i

    // its text, which print shows and .cstr gives: (1.5-2.0.i), each part
    // an f128's text, every digit of 36, both parts always
    let string:String {
        let real = self.real.string
        let imag = self.imag.string
        return cf128_text(real.cstr, imag.cstr)
    }
    // its parts' texts with a sign always, and their hex floats
    let dec:String {
        let real = self.real.dec
        let imag = self.imag.dec
        return cf128_text(real.cstr, imag.cstr)
    }
    let hex:String {
        let real = self.real.hex
        let imag = self.imag.hex
        return cf128_text(real.cstr, imag.cstr)
    }
}

extend f128 {
    let i:cf128 { (cf128){(f128){0, 0}, self} }           // x rotated a quarter turn: cf128(0, x)
}

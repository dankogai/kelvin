// modules/f128.k - IEEE 754's binary128 (#811), the prelude's: a floating-point
// number of 113 bits of significand and 15 of exponent, the same bits on
// every platform, written in Kelvin alone, in integer arithmetic. C's own
// 128-bit float is not asked: Apple's clang has none, and C's long double
// is another size on each platform (clongdouble, #810).
// Built by kelvinc --prelude into f128.kh and an object that libkelvin
// holds; a program that names f128 or float128 has it with no import.
// cf128, a complex number of two f128s (#832), is at its end, with its
// functions, of the same working number (#837), and a program that
// names cf128 or complexFloat128 has the module too.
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
// exactly by the prelude's BigInt. Its functions, exp, log, pow, the
// sines and their kin (#835, #836), are reckoned in a working number
// of 256 bits, of the file's own, and rounded once.
#import <BigInt>
#import <math.h> as C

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
let f128(b:bool):f128 { b ? f128_pack(false, 0, 1, false) : f128_a_zero(false) }   // 1.0 of true and 0.0 of false, as C converts (#844)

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
// 180 bits (#815, #823). The sines and their inverses follow them
// (#836).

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
// and of one not whole a NaN. At a 0, an infinity and a NaN as C's
// (#885): anything to the 0 is 1 and 1 to anything, a NaN too; -1 to an
// infinity is 1; a 0 and an infinity keep their sign to an odd y
let pow(x:f128, y:f128):f128 {
    if f128_is_zero(y) || f128_cmp(x, f128(1 as i64)) == 0 { return f128(1 as i64) }
    if f128_is_nan(x) || f128_is_nan(y) { return f128_a_nan() }
    let down = f128_neg_of(y)
    let whole = !f128_is_inf(y) && f128_cmp(y, f128_whole(y, 0)) == 0
    if f128_is_inf(x) || f128_is_zero(x) {
        let r = down == f128_is_inf(x) ? f128_a_zero(false) : f128_an_inf(false)
        return f128_neg_of(x) && whole && f128_w_odd(y) ? f128_w_flip(r) : r
    }
    if f128_is_inf(y) {
        let c:i64 = f128_w_beside_one(x)
        if c == 0 { return f128(1 as i64) }
        return (c > 0) != down ? f128_an_inf(false) : f128_a_zero(false)
    }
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

// ---------- the sines and their inverses (#836) ----------

// half of pi
let f128_w_pio2():f128_w { f128_w_bits(-255, 0xC90FDAA22168C234, 0xC4C6628B80DC1CD1, 0x29024E088A67CC74, 0x020BBEA63B139B22) }

// the bits of 2 / pi after the point, 16896 of them, word i of 264, the
// top one first; past either end 0. Written by tools/f128_two_over_pi.py
let f128_w_two_over_pi(i:i64):u64 {
    let bits:[u64](264) = [
        0xA2F9836E4E441529, 0xFC2757D1F534DDC0, 0xDB6295993C439041, 0xFE5163ABDEBBC561,
        0xB7246E3A424DD2E0, 0x06492EEA09D1921C, 0xFE1DEB1CB129A73E, 0xE88235F52EBB4484,
        0xE99C7026B45F7E41, 0x3991D639835339F4, 0x9C845F8BBDF9283B, 0x1FF897FFDE05980F,
        0xEF2F118B5A0A6D1F, 0x6D367ECF27CB09B7, 0x4F463F669E5FEA2D, 0x7527BAC7EBE5F17B,
        0x3D0739F78A5292EA, 0x6BFB5FB11F8D5D08, 0x56033046FC7B6BAB, 0xF0CFBC209AF4361D,
        0xA9E391615EE61B08, 0x6599855F14A06840, 0x8DFFD8804D732731, 0x06061556CA73A8C9,
        0x60E27BC08C6B47C4, 0x19C367CDDCE8092A, 0x8359C4768B961CA6, 0xDDAF44D15719053E,
        0xA5FF07053F7E33E8, 0x32C2DE4F98327DBB, 0xC33D26EF6B1E5EF8, 0x9F3A1F35CAF27F1D,
        0x87F121907C7C246A, 0xFA6ED5772D30433B, 0x15C614B59D19C3C2, 0xC4AD414D2C5D000C,
        0x467D862D71E39AC6, 0x9B0062337CD2B497, 0xA7B4D55537F63ED7, 0x1810A3FC764D2A9D,
        0x64ABD770F87C6357, 0xB07AE715175649C0, 0xD9D63B3884A7CB23, 0x24778AD623545AB9,
        0x1F001B0AF1DFCE19, 0xFF319F6A1E666157, 0x9947FBACD87F7EB7, 0x652289E83260BFE6,
        0xCDC4EF09366CD43F, 0x5DD7DE16DE3B5892, 0x9BDE2822D2E88628, 0x4D58E232CAC616E3,
        0x08CB7DE050C017A7, 0x1DF35BE01834132E, 0x6212830148835B8E, 0xF57FB0ADF2E91E43,
        0x4A48D36710D8DDAA, 0x425FAECE616AA428, 0x0AB499D3F2A6067F, 0x775C83C2A3883C61,
        0x78738A5A8CAFBDD7, 0x6F63A62DCBBFF4EF, 0x818D67C12645CA55, 0x36D9CAD2A8288D61,
        0xC277C9121426049B, 0x4612C459C444C5C8, 0x91B24DF31700AD43, 0xD4E5492910D5FDFC,
        0xBE00CC941EEECE70, 0xF53E1380F1ECC3E7, 0xB328F8C79405933E, 0x71C1B3092EF3450B,
        0x9C12887B20AB9FB5, 0x2EC292472F327B6D, 0x550C90A7721FE76B, 0x96CB314A1679E279,
        0x4189DFF49794E884, 0xE6E29731996BED88, 0x365F5F0EFDBBB49A, 0x486CA46742727132,
        0x5D8DB8159F09E5BC, 0x25318D3974F71C05, 0x30010C0D68084B58, 0xEE2C90AA4702E774,
        0x24D6BDA67DF77248, 0x6EEF169FA6948EF6, 0x91B45153D1F20ACF, 0x3398207E4BF56863,
        0xB25F3EDD035D407F, 0x8985295255C06437, 0x10D86D324832754C, 0x5BD4714E6E5445C1,
        0x090B69F52AD56614, 0x9D072750045DDB3B, 0xB4C576EA17F9877D, 0x6B49BA271D296996,
        0xACCCC65414AD6AE2, 0x9089D98850722CBE, 0xA4049407777030F3, 0x27FC00A871EA49C2,
        0x663DE06483DD9797, 0x3FA3FD94438C860D, 0xDE41319D39928C70, 0xDDE7B7173BDF082B,
        0x3715A0805C93805A, 0x921110D8E80FAF80, 0x6C4BFFDB0F903876, 0x185915A562BBCB61,
        0xB989C7BD401004F2, 0xD2277549F6B6EBBB, 0x22DBAA140A2F2689, 0x768364333B091A94,
        0x0EAA3A51C2A31DAE, 0xEDAF12265C4DC26D, 0x9C7A2D9756C0833F, 0x03F6F0098C402B99,
        0x316D07B43915200C, 0x5BC3D8C492F54BAD, 0xC6A5CA4ECD37A736, 0xA9E69492AB6842DD,
        0xDE6319EF8C76528B, 0x6837DBFCABA1AE31, 0x15DFA1AE00DAFB0C, 0x664D64B705ED3065,
        0x29BF56573AFF47B9, 0xF96AF3BE75DF9328, 0x3080ABF68C6615CB, 0x040622FA1DE4D9A4,
        0xB33D8F1B5709CD36, 0xE9424EA4BE13B523, 0x331AAAF0A8654FA5, 0xC1D20F3F0BCD785B,
        0x76F923048B7B7217, 0x8953A6C6E26E6F00, 0xEBEF584A9BB7DAC4, 0xBA66AACFCF761D02,
        0xD12DF1B1C1998C77, 0xADC3DA4886A05DF7, 0xF480C62FF0AC9AEC, 0xDDBC5C3F6DDED01F,
        0xC790B6DB2A3A25A3, 0x9AAF009353AD0457, 0xB6B42D297E804BA7, 0x07DA0EAA76A1597B,
        0x2A12162DB7DCFDE5, 0xFAFEDB89FDBE896C, 0x76E4FCA90670803E, 0x156E85FF87FD073E,
        0x2833676186182AEA, 0xBD4DAFE7B36E6D8F, 0x3967955BBF3148D7, 0x8416DF30432DC735,
        0x6125CE70C9B8CB30, 0xFD6CBFA200A4E46C, 0x05A0DD5A476F21D2, 0x1262845CB9496170,
        0xE0566B0152993755, 0x50B7D51EC4F1335F, 0x6E13E4305DA92E85, 0xC3B21D3632A1A4B7,
        0x08D4B1EA21F716E4, 0x698F77FF2780030C, 0x2D408DA0CD4F99A5, 0x20D3A2B30A5D2F42,
        0xF9B4CBDA11D0BE7D, 0xC1DB9BBD17AB81A2, 0xCA5C6A0817552E55, 0x0027F0147F8607E1,
        0x640B148D4196DEBE, 0x872AFDDAB6256B34, 0x897BFEF3059EBFB9, 0x4F6A68A82A4A5AC4,
        0x4FBCF82D985AD795, 0xC7F48D4D0DA63A20, 0x5F57A4B13F149538, 0x800120CC86DD71B6,
        0xDEC9F560BF11654D, 0x6B0701ACB08CD0C0, 0xB24855510EFB1EC3, 0x72953B06A33540C0,
        0x7BDC06CC45E0FA29, 0x4EC8CAD641F3E8DE, 0x647CD8649B31BED9, 0xC397A4D45877C5E3,
        0x6913DAF03C3ABA46, 0x18465F7555F5BDD2, 0xC6926E5D2EACED44, 0x0E423E1C87C461E9,
        0xFD29F3D6E7CA7C22, 0x35916FC5E0088DD7, 0xFFE26A6EC6FDB0C1, 0x0893745D7CB2AD6B,
        0x9D6ECD7B723E6A11, 0xC6A9CFF7DF7329BA, 0xC9B55100B70DB2E2, 0x24BA74607DE58AD8,
        0x742C150D0C188194, 0x667E162901767A9F, 0xBEFDFDEF4556367E, 0xD913D9ECB9BA8BFC,
        0x97C427A831C36EF1, 0x36C59456A8D8B5A8, 0xB40ECCCF2D891234, 0x576F89562CE3CE99,
        0xB920D6AA5E6B9C2A, 0x3ECC5F114A0BFDFB, 0xF4E16D3B8E2C86E2, 0x84D4E9A9B4FCD1EE,
        0xEFC9352E61392F44, 0x2138C8D91B0AFC81, 0x6A4AFBD81C2F84B4, 0x538C994ECC2254DC,
        0x552AD6C6C096190B, 0xB8701A649569605A, 0x26EE523F0F117F11, 0xB5F4F5CBFC2DBC34,
        0xEEBC34CC5DE8605E, 0xDD9B8E67EF3392B8, 0x17C99B5861BC57E1, 0xC68351103ED84871,
        0xDDDD1C2DA118AF46, 0x2C21D7F359987AD9, 0xC0549EFA864FFC06, 0x56AE79E536228922,
        0xAD38DC9367AAE855, 0x3826829BE7CAA40D, 0x51B133990ED7A948, 0x0569F0B265A7887F,
        0x974C8836D1F9B392, 0x214A827B21CF98DC, 0x9F405547DC3A74E1, 0x42EB67DF9DFE5FD4,
        0x5EA4677B7AACBAA2, 0xF65523882B55BA41, 0x086E59862A218347, 0x39E6E389D49EE540,
        0xFB49E956FFCA0F1C, 0x8A59C52BFA94C5C1, 0xD3CFC50FAE5ADB86, 0xC5476243853B8621,
        0x94792C8761107B4C, 0x2A1A2C8012BF4390, 0x2688893C78E4C4A8, 0x7BDBE5C23AC4EAF4,
        0x268A67F7BF920D2B, 0xA365B1933D0B7CBD, 0xDC51A463DD27DDE1, 0x6919949A9529A828,
        0xCE68B4ED09209F44, 0xCA984E638270237C, 0x7E32B90F8EF5A7E7, 0x561408F1212A9DB5,
        0x4D7E6F5119A5ABF9, 0xB5D6DF8261DD9602, 0x36169F3AC4A1A283, 0x6DED727A8D39A9B8,
        0x825C326B5B2746ED, 0x34007700D255F4FC, 0x4D59018071E0E13F, 0x89B295F364A8F1AE,
        0xA74B38FC4CEAB2BB, 0x47270BABC3A734BA, 0x6052DD34F8563AEB, 0x7E8A31BB365895B7

    ]
    return i < 0 || i >= 264 ? 0 : bits[i]
}

// |x| less its whole quarter turns, r, from a quarter of pi below 0 to
// one above, and their count's last two bits in turns^; x finite, of
// magnitude a half and more. x is M * 2^E, M whole: of 2 / pi's bits
// those from the place E - 1 are taken, the ones above them making
// whole turns alone, 512 of them, and M times them, cut to 512 bits, is
// x * 2 / pi less whole turns, two bits above the point. The 114 at its
// low end are not sure, and it has 124 zeros after the point at most, no
// f128 being nearer a whole quarter turn, as the continued fraction of
// each exponent's bits tells (tools/f128_two_over_pi.py nearest): 256
// good bits and more are left
let f128_w_turns(x:f128, turns:i64^):f128_w {
    let m:u128 = f128_sig(x)
    let first:i64 = f128_pow(x) - 2                     // the window's first bit, counted from 0 at the point
    var w:[u64](8) = [0, 0, 0, 0, 0, 0, 0, 0]           // the window, its low word first
    for k in 0..<8 {
        let b:i64 = first + 64 * (7 - k)
        if b > -64 {
            let at:i64 = b >= 0 ? b / 64 : -1
            let sh:i64 = b - 64 * at
            w[k] = f128_w_two_over_pi(at) << sh
            if sh > 0 { w[k] |= f128_w_two_over_pi(at + 1) >> (64 - sh) }
        }
    }
    let m0:u128 = (m as u64) as u128
    let m1:u128 = m >> 64
    var p:[u64](8) = [0, 0, 0, 0, 0, 0, 0, 0]
    var carry:u128 = 0
    for i in 0..<8 {
        let t:u128 = (w[i] as u128) * m0 + carry
        p[i] = t as u64
        carry = t >> 64
    }
    carry = 0
    for i in 0..<7 {
        let t:u128 = (w[i] as u128) * m1 + (p[i + 1] as u128) + carry
        p[i + 1] = t as u64
        carry = t >> 64
    }
    var q:i64 = (p[7] >> 62) as i64
    p[7] &= 0x3fffffffffffffff
    var below = false
    if (p[7] >> 61) == 1 {                              // a half and more: one more turn, less what is left to it
        q += 1
        below = true
        var c:u64 = 1
        for i in 0..<8 {
            p[i] = ~p[i] + c
            if p[i] != 0 { c = 0 }
        }
        p[7] &= 0x3fffffffffffffff
    }
    turns^ = q & 3
    var t:i64 = 7
    while t > 0 && p[t] == 0 { t -= 1 }
    if p[t] == 0 { return f128_w_zero() }
    let p1:u64 = t >= 1 ? p[t - 1] : 0
    let p2:u64 = t >= 2 ? p[t - 2] : 0
    let p3:u64 = t >= 3 ? p[t - 3] : 0
    let p4:u64 = t >= 4 ? p[t - 4] : 0
    var h:u128 = ((p[t] as u128) << 64) | (p1 as u128)
    var l:u128 = ((p2 as u128) << 64) | (p3 as u128)
    let up:i64 = 127 - f128_top(h)
    if up > 0 {
        h = (h << up) | (l >> (128 - up))
        l = l << up
        if up > 64 {
            l |= (p4 as u128) << (up - 64)
        } else {
            l |= (p4 as u128) >> (64 - up)
        }
    }
    let f:f128_w = (f128_w){below, 64 * (t - 3) - 510 - up, h, l}
    return f128_w_mul(f, f128_w_pio2())
}

// the sine and the cosine of r, of magnitude 0.8 and less, by their
// series
let f128_w_sin(r:f128_w):f128_w {
    if r.hi == 0 { return r }
    let r2 = f128_w_mul(r, r)
    var sum = r
    var term = r
    var n:u64 = 2
    while true {
        term = f128_w_neg(f128_w_over(f128_w_mul(term, r2), n * (n + 1)))
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        n += 2
    }
    return sum
}
let f128_w_cos(r:f128_w):f128_w {
    let r2 = f128_w_mul(r, r)
    var sum = f128_w_one()
    var term = f128_w_one()
    var n:u64 = 1
    while r2.hi != 0 {
        term = f128_w_neg(f128_w_over(f128_w_mul(term, r2), n * (n + 1)))
        if term.e < -520 { break }
        sum = f128_w_add(sum, term)
        n += 2
    }
    return sum
}

// the sine, the cosine and the tangent of |x|, numbered 0, 1 and 2: x
// finite and no 0
let f128_w_wave(f:i64, x:f128):f128_w {
    var q:i64 = 0
    var r = f128_w_abs(f128_w(x))
    if f128_w_high(x) >= -1 { r = f128_w_turns(x, &q) }
    if f == 2 {
        let s = f128_w_sin(r)
        let c = f128_w_cos(r)
        return (q & 1) == 0 ? f128_w_div(s, c) : f128_w_neg(f128_w_div(c, s))
    }
    let k:i64 = (q + f) & 3                             // the cosine is the sine a quarter turn on
    let v = (k & 1) == 0 ? f128_w_sin(r) : f128_w_cos(r)
    return k >= 2 ? f128_w_neg(v) : v
}

// the angle whose tangent is x: of one above 1, half of pi less that of
// 1 / x; the angle halved three times, a / (1 + sqrt(1 + a²)) its
// tangent, where a is not small already; and the series a - a³/3 + ...
let f128_w_atan(x:f128_w):f128_w {
    if x.hi == 0 { return x }
    var a = f128_w_abs(x)
    let one = f128_w_one()
    let big = a.e + 256 > 0
    if big { a = f128_w_div(one, a) }
    var halves:i64 = 0
    while halves < 3 && a.e + 256 > -4 {
        a = f128_w_div(a, f128_w_add(one, f128_w_sqrt(f128_w_add(one, f128_w_mul(a, a)))))
        halves += 1
    }
    var sum = a
    if a.hi != 0 {
        let a2 = f128_w_mul(a, a)
        var power = a
        var n:u64 = 3
        while true {
            power = f128_w_neg(f128_w_mul(power, a2))
            let term = f128_w_over(power, n)
            if term.e < sum.e - 262 { break }
            sum = f128_w_add(sum, term)
            n += 2
        }
        sum.e += halves
    }
    if big { sum = f128_w_sub(f128_w_pio2(), sum) }
    return (f128_w){x.neg, sum.e, sum.hi, sum.lo}
}

// the root of 1 - a², of (1 - a)(1 + a), 1 - a exact: the cosine of the
// angle whose sine is a, a from 0 to 1
let f128_w_cathetus(a:f128_w):f128_w {
    let one = f128_w_one()
    return f128_w_sqrt(f128_w_mul(f128_w_sub(one, a), f128_w_add(one, a)))
}

// the sine, the cosine and the tangent: of an infinity a NaN, and of a
// zero the sine and the tangent are that zero
let sin(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    let v = f128_w_wave(0, x)
    return f128_of_w(f128_neg_of(x) ? f128_w_neg(v) : v)
}
let cos(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) { return f128_a_nan() }
    if f128_is_zero(x) { return f128(1 as i64) }
    return f128_of_w(f128_w_wave(1, x))
}
let tan(x:f128):f128 {
    if f128_is_nan(x) || f128_is_inf(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    let v = f128_w_wave(2, x)
    return f128_of_w(f128_neg_of(x) ? f128_w_neg(v) : v)
}
// the angles whose sine and whose cosine is x, x from -1 to 1, and a NaN
// past them: of the tangent x / sqrt(1 - x²), and of what it is 1 over
let asin(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    let c:i64 = f128_w_beside_one(x)
    if c > 0 { return f128_a_nan() }
    var r = f128_w_pio2()
    if c < 0 {
        let a = f128_w_abs(f128_w(x))
        r = f128_w_atan(f128_w_div(a, f128_w_cathetus(a)))
    }
    return f128_of_w(f128_neg_of(x) ? f128_w_neg(r) : r)
}
let acos(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return f128_of_w(f128_w_pio2()) }
    let c:i64 = f128_w_beside_one(x)
    if c > 0 { return f128_a_nan() }
    let pi = f128_w_scale(f128_w_pio2(), 1)
    if c == 0 { return f128_neg_of(x) ? f128_of_w(pi) : f128_a_zero(false) }
    let a = f128_w_abs(f128_w(x))
    let r = f128_w_atan(f128_w_div(f128_w_cathetus(a), a))
    return f128_of_w(f128_neg_of(x) ? f128_w_sub(pi, r) : r)
}
// the angle whose tangent is x: of an infinity half of pi, with its sign
let atan(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_zero(x) { return x }
    if f128_is_inf(x) { return f128_of_w((f128_w){f128_neg_of(x), -255, f128_w_pio2().hi, f128_w_pio2().lo}) }
    return f128_of_w(f128_w_atan(f128_w(x)))
}
// the angle of the point (x, y), from -pi to pi, with y's sign: of |y| /
// |x|, and pi less it left of 0. Of a y that is 0 it is that zero right
// of 0, and 0 or pi else, by the sign of x; beside an infinity a
// quarter of pi's multiple. A zero's sign is y's, and x's of -0.0 is
// left of 0, as C's (#885)
let atan2(y:f128, x:f128):f128 {
    if f128_is_nan(y) || f128_is_nan(x) { return f128_a_nan() }
    let left = f128_neg_of(x)
    let pi = f128_w_scale(f128_w_pio2(), 1)
    if f128_is_zero(y) {
        if !left { return y }
        return f128_of_w(f128_neg_of(y) ? f128_w_neg(pi) : pi)
    }
    var r = f128_w_pio2()
    if f128_is_inf(y) {
        if f128_is_inf(x) { r = left ? f128_w_scale(f128_w_mul(pi, f128_w_of(3)), -2) : f128_w_scale(pi, -2) }
    } else if f128_is_inf(x) {
        if !left { return f128_a_zero(f128_neg_of(y)) }
        r = pi
    } else if !f128_is_zero(x) {
        r = f128_w_atan(f128_w_div(f128_w_abs(f128_w(y)), f128_w_abs(f128_w(x))))
        if left { r = f128_w_sub(pi, r) }
    }
    return f128_of_w(f128_neg_of(y) ? f128_w_neg(r) : r)
}

extend f128 {
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let atan2(x:Self):Self { atan2(self, x) }
}

// ---------- the rest of math.h's (#839) ----------

// An f64's functions that an f128 had not, so that it has all of
// them: exp2, fma, fmod, fmin, fmax, copysign, and floor, ceil, round,
// trunc, fabs and abs as functions; and x.isnan, x.isinf, x.isfinite
// and x.bool, and n.f128 of a number. Each is the nearest f128, as the
// rest: exp2 of the working number, the others exact.

// 2 to the x: of a whole x exactly, and else 2 to its whole part times
// e to what is left times log(2), each part exact
let exp2(x:f128):f128 {
    if f128_is_nan(x) { return f128_a_nan() }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128_a_zero(false) : x }
    if f128_is_zero(x) { return f128(1 as i64) }
    if f128_w_high(x) > 15 { return f128_neg_of(x) ? f128_a_zero(false) : f128_an_inf(false) }
    let k = f128_whole(x, 3)
    let n:i64 = k.i64
    let r = f128_add(x, f128_w_flip(k))                 // exact: from -1/2 to 1/2
    if f128_is_zero(r) { return f128(1, n, 1) }
    let e = f128_w_exp(f128_w_mul(f128_w(r), f128_w_add(f128_w_ln2a(), f128_w_ln2b())))
    return f128_of_w(f128_w_scale(e, n))
}

// x * y + z, rounded once: the product whole and the sum whole, in
// BigInts. Where the two are 400 bits apart and more the lesser is a
// bit far below the greater, which rounds as it does
let fma(x:f128, y:f128, z:f128):f128 {
    if f128_is_nan(x) || f128_is_nan(y) || f128_is_nan(z) { return f128_a_nan() }
    let p = f128_mul(x, y)
    if f128_is_inf(x) || f128_is_inf(y) || f128_is_inf(z) || f128_is_zero(x) || f128_is_zero(y) { return f128_add(p, z) }
    if f128_is_zero(z) { return p }
    let a = f128_parts(x)
    let b = f128_parts(y)
    let c = f128_parts(z)
    var mp = BigInt(a.sig) * BigInt(b.sig)
    var ep:i64 = a.pow + b.pow
    var mz = BigInt(c.sig)
    var ez:i64 = c.pow
    if ep - ez > 400 {
        mz = BigInt(1)
        ez = ep - 400
    } else if ez - ep > 400 {
        mp = BigInt(1)
        ep = ez - 400
    }
    let low:i64 = ep < ez ? ep : ez
    if f128_neg_of(x) != f128_neg_of(y) { mp = -mp }
    if f128_neg_of(z) { mz = -mz }
    let s = (mp << (ep - low)) + (mz << (ez - low))
    if s.isZero { return f128_a_zero(false) }
    let r = f128_of_big(s.abs, low)
    return s.isNegative ? f128_w_flip(r) : r
}

// what is left of x when y is taken from it a whole number of times,
// x % y
let fmod(x:f128, y:f128):f128 { f128_rem(x, y) }

// the lesser and the greater, a NaN beside a number being left out, as
// C's; of two zeros -0.0 is the lesser
let fmin(x:f128, y:f128):f128 {
    if f128_is_nan(x) { return y }
    if f128_is_nan(y) { return x }
    let c:i64 = f128_cmp(x, y)
    if c == 0 { return f128_neg_of(x) ? x : y }
    return c < 0 ? x : y
}
let fmax(x:f128, y:f128):f128 {
    if f128_is_nan(x) { return y }
    if f128_is_nan(y) { return x }
    let c:i64 = f128_cmp(x, y)
    if c == 0 { return f128_neg_of(x) ? y : x }
    return c > 0 ? x : y
}

// x's magnitude with y's sign
let copysign(x:f128, y:f128):f128 { (f128){x.lo, (x.hi & 0x7fffffffffffffff) | (y.hi & 0x8000000000000000)} }

// the whole numbers about x, and its magnitude, as functions, as an
// f64's
let floor(x:f128):f128 { f128_whole(x, 1) }
let ceil(x:f128):f128 { f128_whole(x, 2) }
let trunc(x:f128):f128 { f128_whole(x, 0) }
let round(x:f128):f128 { f128_whole(x, 3) }
let fabs(x:f128):f128 { f128_w_size(x) }
let abs(x:f128):f128 { f128_w_size(x) }

extend f128 {
    let exp2():Self { exp2(self) }
    let fma(y:Self, z:Self):Self { fma(self, y, z) }
    let fmod(y:Self):Self { fmod(self, y) }
    let fmin(y:Self):Self { fmin(self, y) }
    let fmax(y:Self):Self { fmax(self, y) }
    let copysign(y:Self):Self { copysign(self, y) }

    // math's names of an f64's tests, and C's truth of a number: all but
    // a zero are true, a NaN too
    let isnan:bool { f128_is_nan(self) }
    let isinf:bool { f128_is_inf(self) }
    let isfinite:bool { f128_exp_of(self) != 0x7fff }
    let bool:bool { !f128_is_zero(self) }
    let f128:f128 { self }                              // x.f128 is x, as d.f64 is d
}

// n.f128 of a number, f128(n), as n.f64 is f64(n)
extend i8 { let f128:f128 { f128(self) } }
extend i16 { let f128:f128 { f128(self) } }
extend i32 { let f128:f128 { f128(self) } }
extend i64 { let f128:f128 { f128(self) } }
extend i128 { let f128:f128 { f128(self) } }
extend u8 { let f128:f128 { f128(self) } }
extend u16 { let f128:f128 { f128(self) } }
extend u32 { let f128:f128 { f128(self) } }
extend u64 { let f128:f128 { f128(self) } }
extend u128 { let f128:f128 { f128(self) } }
extend f32 { let f128:f128 { f128(self) } }
extend f64 { let f128:f128 { f128(self) } }

// ---------- erf and erfc (#840) ----------

// 2 / the root of pi
let f128_w_two_over_root_pi():f128_w { f128_w_bits(-255, 0x906EBA8214DB688D, 0x71D48A7F6BFEC344, 0x1409A0EBAC3E7517, 0x39A15830CCE620B0) }

// erf of a, 0 and more, below 2.5: 2 / the root of pi, times e^-a²,
// times the sum of 2^n a^(2n+1) / (1 * 3 * ... * (2n+1)), whose terms
// are all above 0, so that none cancels
let f128_w_erf_series(a:f128_w):f128_w {
    if a.hi == 0 { return a }
    let a2 = f128_w_mul(a, a)
    let two_a2 = f128_w_scale(a2, 1)
    var sum = a
    var term = a
    var n:u64 = 3
    while true {
        term = f128_w_over(f128_w_mul(term, two_a2), n)
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        n += 2
    }
    return f128_w_mul(f128_w_mul(sum, f128_w_exp(f128_w_neg(a2))), f128_w_two_over_root_pi())
}

// erfc of a, 2.5 and more: e^-a² / the root of pi times 2a / (2a² + 1 -
// 1*2 / (2a² + 5 - 3*4 / (2a² + 9 - ...))), Laplace's continued fraction
// in its even form, reckoned from its end. The count of its levels,
// 2700 / a² and 20, gives 262 bits and more from 2.5 to the greatest
let f128_w_erfc_fraction(a:f128_w, x:f128):f128_w {
    let d:f64 = x.f64
    let n:i64 = (2700.0 / (d * d)) as i64 + 20
    let a2 = f128_w_mul(a, a)
    let y = f128_w_scale(a2, 1)
    var t = f128_w_zero()
    var k:i64 = n
    while k > 0 {
        let den = f128_w_sub(f128_w_add(y, f128_w_of(4 * k + 1)), t)
        t = f128_w_div(f128_w_of((2 * k - 1) * (2 * k)), den)
        k -= 1
    }
    let q = f128_w_div(f128_w_scale(a, 1), f128_w_sub(f128_w_add(y, f128_w_one()), t))
    return f128_w_scale(f128_w_mul(f128_w_mul(q, f128_w_exp(f128_w_neg(a2))), f128_w_two_over_root_pi()), -1)
}

// whether |x| is below 2.5
let f128_w_below_two_and_half(x:f128):bool { f128_cmp(f128_w_size(x), f128(5 as i64) / 2) < 0 }

// the error function, odd: of 2.5 and more 1 less erfc; of an
// infinity 1 with its sign
let erf(x:f128):f128 {
    if f128_is_nan(x) || f128_is_zero(x) { return x }
    if f128_is_inf(x) { return f128(f128_neg_of(x) ? -1 as i64 : 1 as i64) }
    let a = f128_w_abs(f128_w(x))
    var r = f128_w_zero()
    if f128_w_below_two_and_half(x) {
        r = f128_w_erf_series(a)
    } else if f128_w_high(x) >= 7 {
        r = f128_w_one()                                // erfc below 2^-16000
    } else {
        r = f128_w_sub(f128_w_one(), f128_w_erfc_fraction(a, x))
    }
    return f128_of_w((f128_w){f128_neg_of(x), r.e, r.hi, r.lo})
}

// 1 less erf: of what is below 0 1 and erf of its magnitude; below 2.5
// 1 less the series, which loses 11 bits at most; past it the
// continued fraction, and past some 106.6 0
let erfc(x:f128):f128 {
    if f128_is_nan(x) { return x }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128(2 as i64) : f128_a_zero(false) }
    if f128_is_zero(x) { return f128(1 as i64) }
    let a = f128_w_abs(f128_w(x))
    if f128_neg_of(x) {
        if f128_w_below_two_and_half(x) { return f128_of_w(f128_w_add(f128_w_one(), f128_w_erf_series(a))) }
        if f128_w_high(x) >= 7 { return f128(2 as i64) }
        return f128_of_w(f128_w_sub(f128_w_of(2), f128_w_erfc_fraction(a, x)))
    }
    if f128_w_below_two_and_half(x) { return f128_of_w(f128_w_sub(f128_w_one(), f128_w_erf_series(a))) }
    if f128_w_high(x) >= 7 { return f128_a_zero(false) }
    return f128_of_w(f128_w_erfc_fraction(a, x))
}

extend f128 {
    let erf():Self { erf(self) }
    let erfc():Self { erfc(self) }
}

// ---------- lgamma and tgamma (#841) ----------

// Stirling's coefficients, B(2k) / (2k(2k - 1)), of k from 1 to 34; written by tools/f128_gamma_table.py
let f128_w_stirling(k:i64):f128_w {
    let w:[u64](136) = [
        0xAAAAAAAAAAAAAAAA, 0xAAAAAAAAAAAAAAAA, 0xAAAAAAAAAAAAAAAA, 0xAAAAAAAAAAAAAAAA,
        0xB60B60B60B60B60B, 0x60B60B60B60B60B6, 0x0B60B60B60B60B60, 0xB60B60B60B60B60B,
        0xD00D00D00D00D00D, 0x00D00D00D00D00D0, 0x0D00D00D00D00D00, 0xD00D00D00D00D00D,
        0x9C09C09C09C09C09, 0xC09C09C09C09C09C, 0x09C09C09C09C09C0, 0x9C09C09C09C09C09,
        0xDCA8F158C7F91AB8, 0x7539C0372A3C5631, 0xFE46AE1D4E700DCA, 0x8F158C7F91AB8753,
        0xFB5586CCC9E3E40F, 0xB5586CCC9E3E40FB, 0x5586CCC9E3E40FB5, 0x586CCC9E3E40FB55,
        0xD20D20D20D20D20D, 0x20D20D20D20D20D2, 0x0D20D20D20D20D20, 0xD20D20D20D20D20D,
        0xF21436587A9CBEE1, 0x032547698BADCFF2, 0x1436587A9CBEE103, 0x2547698BADCFF214,
        0xB7F4B1C0F033FFD0, 0xC3B7F4B1C0F033FF, 0xD0C3B7F4B1C0F033, 0xFFD0C3B7F4B1C0F0,
        0xB23B3808C0F9CF6D, 0xEDCE7312CC3EA607, 0x48B14C1F4AA70223, 0xB3808C0F9CF6DEDC,
        0xD672219167002D3A, 0x7A9C886459C00B4E, 0x9EA72219167002D3, 0xA7A9C886459C00B4,
        0x9CD9292E6660D55B, 0x3F712EB9E07CA39D, 0xB44A9292E6660D55, 0xB3F712EB9E07CA39,
        0x8911A740DA740DA7, 0x40DA740DA740DA74, 0x0DA740DA740DA740, 0xDA740DA740DA740D,
        0x8D0CC570E255BF59, 0xFF6EEC24B48FF1B3, 0x94D92E2FD250842C, 0x8D541CDBCBC68B5D,
        0xA8D1044D3708D1C2, 0x19EE4FDC4469CCAE, 0xDCB00698234D582B, 0x96093D5EE562C084,
        0xE8844D8A169ABBC4, 0x06169ABBC406169A, 0xBBC406169ABBC406, 0x169ABBC406169ABB,
        0xB694D07B219DBCC4, 0x8676F31219DBCC48, 0x676F31219DBCC486, 0x76F31219DBCC4867,
        0xA2288CECF23376AE, 0xA6024D5C49761634, 0xDA88C0793F07A1F8, 0xF3066B7EA521C5CD,
        0xA1BBCDE4EA012735, 0x0B88127350B88127, 0x350B88127350B881, 0x27350B88127350B8,
        0xB4005BDE03D4642A, 0x243581714AF642A2, 0x43581714AF642A24, 0x3581714AF642A243,
        0xDE466B7C78FBAAE3, 0xC3A9E6DAEAE46D98, 0xEEECAC9E8573ED1E, 0xAAC0952D3B2DCF5D,
        0x977D762877729BCB, 0x40509F4FD884644B, 0x72037C5E151661B4, 0xCBD569367A8E3A5C,
        0xE2E1337F5AF0BED9, 0x0B6B0A352D4F335C, 0x83DA6597D3226A6F, 0x46BA523A04C2CB44,
        0xB9E094058AD89016, 0xB4F92FF986CDEEA2, 0x09D8D881AD457156, 0x1F50A7D30F4B3A8C,
        0xA5F7EEF9E71AC7C8, 0x0326AB4CC8BF3F7C, 0x478F4715B08640E9, 0x0B3D95ED5188A0D9,
        0xA0EF80E57954084C, 0xDA64925C6C86491A, 0x694DEEF08CB9CEBD, 0x071730F3C513F899,
        0xA8EBFE48DA17DD99, 0x9790760B0CE0256E, 0xC758797BF4826900, 0x66BA7710D48231E8,
        0xBF582A433556FB17, 0x24C95AB56CBEC2EF, 0x3BA1B5EF128B1478, 0x2409B737C796CBEC,
        0xE940B3723E6C7D0E, 0x7770E67104316DCB, 0x45C0EB78E86D69D5, 0xEDFBFDAA63368772,
        0x989A150689672663, 0xF8CC3B4F451835E1, 0x174B18C9BD60A7D4, 0xB5C73E81CD5CEE1B,
        0xD5CEC8C0E5ACCFED, 0x58FBED95C39002CC, 0x3D8D4A245F202CC3, 0xD8D4A245F202CC3D,
        0xA00536CAA55D946E, 0x12E5B9C2738F0D8D, 0x4CCAC2A22017F775, 0x6D4CCAC2A22017F7,
        0xFF5CA480718D0478, 0x053990055E272CEC, 0xC135E5D9A18C2463, 0x400E7586295F18D9,
        0xD8CACDE8FD425243, 0x51CE652DA1AC906F, 0x8970D80209ADFA65, 0x618F6933B59EB1CC
    ]
    let e:[i64](34) = [-259, -264, -266, -266, -266, -265, -263, -261, -258, -255, -252, -248, -244, -240, -236, -232, -227, -222, -217, -212, -207, -201, -196, -190, -184, -178, -172, -166, -160, -153, -147, -140, -134, -127]
    let neg:[bool](34) = [false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true, false, true]
    let i:i64 = k - 1
    return (f128_w){neg[i], e[i], ((w[4 * i] as u128) << 64) | (w[4 * i + 1] as u128), ((w[4 * i + 2] as u128) << 64) | (w[4 * i + 3] as u128)}
}

// zeta(k), of k from 2 to 47; written by tools/f128_gamma_table.py
let f128_w_zeta(k:i64):f128_w {
    let w:[u64](184) = [
        0xD28D3312983E9918, 0x73D8912200BACE5E, 0xB5C88DAA81162D8B, 0x33582C031A5EF369,
        0x99DD0027803109C1, 0xB8B8AE2CF3483F8D, 0x8C05BED8BA49A02E, 0xE8A4E3D5896BFB5C,
        0x8A8991563EC241B5, 0xF91211196E5235FB, 0xC586B130B8028592, 0xDE8FEADB673E682D,
        0x84BA0C7653E66DBD, 0x118271E8CCFFA309, 0x85FF4442764FCBB5, 0x1A7F1C89A8016931,
        0x82384C260492247B, 0xED9785A807822B3C, 0x72033291505A1F05, 0x6FDE6D0AD7299762,
        0x811196D0A679C46D, 0x4DFACD442D6216FB, 0x7CE01A95B4DA6851, 0x2D0A4ABE662F56B1,
        0x80859B57C31CB745, 0xF2CE526EDAD3266D, 0xC379CB84EA4D7EC1, 0x2A44BDD258B88BBC,
        0x8041CF9EC0B5AB81, 0x7FD07DD8E6B4333C, 0x1317B1443AB09F61, 0xC038A90C940C5154,
        0x80209719D2DDCBF0, 0xC08F982A180602E9, 0x4E6AE0F24BC265CB, 0xCD59B702B66876D3,
        0x8010318DF2459954, 0x4704E31613975ECD, 0x4B3BB6D38C2577E5, 0xCA86B000FF78685C,
        0x80081052D9669820, 0xCDC841785C2B9599, 0xA100ECB5F1F53BCE, 0x93CC946D6B91E5E6,
        0x80040564E845DEF5, 0x83199647DA2C6EF4, 0x72FA964BC7D814FD, 0xADAAE74F9C5F5712,
        0x800201C95E569C2A, 0xC3C308714D6917B9, 0x395F3B45A8BD02D0, 0x839F59B7A0BFEA11,
        0x80010097BCBF11BE, 0xD0AAF45D7F519D60, 0xDF634B8A9A6CCB7E, 0x0E8CDAF7CB9B3120,
        0x8000803266F59178, 0x79D0156AFFDBC10B, 0x5834005BD89BCE23, 0x41CDD75F45C7D7FF,
        0x80004010C1CDA19A, 0x034DE24813DF174A, 0x33486A1CA01D9356, 0x8EAC5150F40CFECD,
        0x80002005932A6E89, 0x972535C39995BAF2, 0x11D4489E6F9D952C, 0x915688442877319A,
        0x80001001DB08F9BA, 0x49E441F1ECA64193, 0x8E00671DE27E41B7, 0xEB697FE597EBF80B,
        0x800008009E2CA233, 0x74C43F0DBD903D31, 0x9197C67494FF43D7, 0x6562F1145AEFA055,
        0x8000040034AEACA0, 0x4849D9241CD2E8F1, 0x3E16CEB518D26462, 0xCE74059CF327E0ED,
        0x80000200118CD9D8, 0xEF97539F48F8EFD6, 0x130F7FD05848A636, 0xAFC000A0C1ED02F9,
        0x8000010005D8F138, 0x58C5A6C3536152B0, 0xB6572A6A59E82F63, 0xF192EF7232491B46,
        0x8000008001F2CFFE, 0xF08FB5076714609A, 0x7644B4F5AAA5B032, 0x237683C2760B130D,
        0x8000004000A63A95, 0x58CC8BDE2DFB5825, 0x1FB3E71070FFF989, 0x148DFEF66B2C71AE,
        0x800000200037662D, 0x99B320339D43783B, 0xBBAC72EA105274E8, 0x0070DB8FC74A391D,
        0x80000010001276B9, 0x0844A7F52FE255DE, 0x91154D24EE317642, 0x35DDA5A57CB8B747,
        0x8000000800062768, 0x2D715CA8E4913F8C, 0xF977A965A0A37F6E, 0x54626363B0B59AD9,
        0x8000000400020D18, 0x06A1AAFDF5BEBB14, 0x43B3D3450D684FFA, 0xD5F53151E07EDF0C,
        0x800000020000AF05, 0x55D7C2AB673C55B4, 0x1AE354F82EF0B7BA, 0x35CCC6E71D1C54B2,
        0x8000000100003A56, 0x719B966DD00BFA9D, 0x73610D8B24FF19C9, 0x1710C9E266283626,
        0x8000000080001371, 0xFB227A6A8D4C0A99, 0x112BE14BE95E7E67, 0xFFE018EF57303FF3,
        0x800000004000067B, 0x490804B81647446F, 0xD968E2699344FC1E, 0xAA68C8CF3FB02B89,
        0x8000000020000229, 0x15ACA521CB48851D, 0x05F8A6A897CCE82E, 0x9A59AC2A02EB2BA7,
        0x80000000100000B8, 0x5BE41381E21D39C7, 0x5C611D5C3638032F, 0x6CA380F41DDBED0B,
        0x800000000800003D, 0x73CBFF65ED7CFAE9, 0x258F8BB0583E5989, 0x0B74C849FBBD6A55,
        0x8000000004000014, 0x7BE3FE61081F25AD, 0x28B6E128B2D7D991, 0xB57D66081727A934,
        0x8000000002000006, 0xD3F3FF2CFA00DE15, 0x9EA3606CB43A9584, 0x7D800004855268E7,
        0x8000000001000002, 0x46A5FFAB1F4F6171, 0xF20F0656B597E0E2, 0x353C26960541BC90,
        0x8000000000800000, 0xC2372A8B77A6AC8B, 0xABCD5F504D077508, 0x4EE163C93A30DCE7,
        0x8000000000400000, 0x40BD03833DC08180, 0x09CF9CFDEEDD7BC8, 0xD8E598181D2B4878,
        0x8000000000200000, 0x159453D64C29710E, 0x5259D1F7C002F7A6, 0xE2AAFF44A2A3F0A1,
        0x8000000000100000, 0x0731709CBE1A83FE, 0xDF4CA6F1AD395305, 0xFEB3C90FB269AECE,
        0x8000000000080000, 0x0265D0099382E028, 0x127AE04931EFC820, 0xA252C51A4C71FDE2,
        0x8000000000040000, 0x00CC9AA330EEB44C, 0x9915ED294D59519D, 0xD02E45C1C8C92EB7,
        0x8000000000020000, 0x004433891043627E, 0xFF27CF8256D815A1, 0xB1F14AF8507AB8E8,
        0x8000000000010000, 0x0016BBD7B0140669, 0xDE861CFC69BBCF47, 0x1E390711599802D4
    ]
    let e:[i64](46) = [-255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255, -255]
    let i:i64 = k - 2
    return (f128_w){false, e[i], ((w[4 * i] as u128) << 64) | (w[4 * i + 1] as u128), ((w[4 * i + 2] as u128) << 64) | (w[4 * i + 3] as u128)}
}

let f128_w_euler():f128_w { f128_w_bits(-256, 0x93C467E37DB0C7A4, 0xD1BE3F810152CB56, 0xA1CECC3AF65CC019, 0x0C03DF34709AFFBD) }
let f128_w_log_pi():f128_w { f128_w_bits(-255, 0x928682473D0DE85E, 0xAFCAB635421FA4CC, 0x2F36EDF9D9F93037, 0x19C0176577D49847) }
let f128_w_log_root_two_pi():f128_w { f128_w_bits(-256, 0xEB3F8E4325F5A534, 0x94BC900144192023, 0xCFB08F8D13458B4D, 0xDEC6A3133DAA155D) }

// log(gamma(z)) of z, 64 and more, by Stirling's series: (z - 1/2)
// log(z) - z + log(2 pi) / 2 and the coefficients over z, z³, ...,
// till a term is below the sum's 262nd bit
let f128_w_lgamma_far(z:f128_w):f128_w {
    let half = f128_w_scale(f128_w_one(), -1)
    var sum = f128_w_add(f128_w_sub(f128_w_mul(f128_w_sub(z, half), f128_w_log(z)), z), f128_w_log_root_two_pi())
    let inv = f128_w_div(f128_w_one(), z)
    let inv2 = f128_w_mul(inv, inv)
    var power = inv
    var k:i64 = 1
    while k <= 34 {
        let term = f128_w_mul(f128_w_stirling(k), power)
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        power = f128_w_mul(power, inv2)
        k += 1
    }
    return sum
}

// log(gamma(1 + t)), t within 2^-6 of 0: -gamma t and the sum of
// (-1)^k zeta(k) t^k / k, so that a t by 0 keeps its bits
let f128_w_lgamma_by_one(t:f128_w):f128_w {
    if t.hi == 0 { return f128_w_zero() }               // lgamma(1) is +0.0
    var sum = f128_w_neg(f128_w_mul(f128_w_euler(), t))
    let mt = f128_w_neg(t)
    var power = mt
    var k:i64 = 2
    while k <= 47 {
        power = f128_w_mul(power, mt)                    // (-t)^k
        let term = f128_w_over(f128_w_mul(f128_w_zeta(k), power), k as u64)
        if term.e < sum.e - 262 { break }
        sum = f128_w_add(sum, term)
        k += 1
    }
    return sum
}

// log(gamma(z)) of z above 0: by 1 and by 2 of the series, gamma(2 + t)
// being (1 + t) gamma(1 + t); from 64 Stirling's; else Stirling's of z
// moved up to 64, less the log of the product z (z + 1) ... it moved by
let f128_w_lgamma(z:f128_w):f128_w {
    let one = f128_w_one()
    let t1 = f128_w_sub(z, one)
    if t1.hi == 0 || t1.e + 256 <= -6 { return f128_w_lgamma_by_one(t1) }
    let t2 = f128_w_sub(t1, one)
    if t2.hi == 0 || t2.e + 256 <= -6 { return f128_w_add(f128_w_lgamma_by_one(t2), f128_w_log1p(t2)) }
    if z.e + 256 > 6 { return f128_w_lgamma_far(z) }
    var p = z
    var y = f128_w_add(z, one)
    while y.e + 256 <= 6 {                              // y below 64
        p = f128_w_mul(p, y)
        y = f128_w_add(y, one)
    }
    return f128_w_sub(f128_w_lgamma_far(y), f128_w_log(p))
}

// of x below 0 and no whole number: log(pi / |sin(pi x)|), the part of
// the reflection that is not log(gamma(1 - x)); the sine of pi r, r x
// less its nearest whole number, exact, or the cosine of what r is
// short of a half
let f128_w_reflect(x:f128):f128_w {
    let r = f128_w_size(f128_add(x, f128_w_flip(f128_whole(x, 3))))
    let pi = f128_w_scale(f128_w_pio2(), 1)
    var s = f128_w_zero()
    if f128_cmp(r, f128(1 as i64) / 4) <= 0 {
        s = f128_w_sin(f128_w_mul(pi, f128_w(r)))
    } else {
        s = f128_w_cos(f128_w_mul(pi, f128_w(f128_add(f128(1 as i64) / 2, f128_w_flip(r)))))
    }
    return f128_w_sub(f128_w_log_pi(), f128_w_log(s))
}

// whether x is a whole number
let f128_w_whole(x:f128):bool { f128_cmp(x, f128_whole(x, 0)) == 0 }

// the log of the gamma function's magnitude, as C's lgamma: of a zero,
// a whole number below 0 and an infinity +inf; below 0 by Euler's
// reflection, log(pi / |sin(pi x)|) less log(gamma(1 - x))
let lgamma(x:f128):f128 {
    if f128_is_nan(x) { return x }
    if f128_is_inf(x) || f128_is_zero(x) { return f128_an_inf(false) }
    if !f128_neg_of(x) { return f128_of_w(f128_w_lgamma(f128_w(x))) }
    if f128_w_whole(x) { return f128_an_inf(false) }
    let z = f128_w_sub(f128_w_one(), f128_w(x))
    return f128_of_w(f128_w_sub(f128_w_reflect(x), f128_w_lgamma(z)))
}

// the gamma function: e to lgamma, with its sign below 0, which is that
// of (-1) to the whole part below x; of +0 and -0 +inf and -inf, of a
// whole number below 0 and of -inf a NaN
let tgamma(x:f128):f128 {
    if f128_is_nan(x) { return x }
    if f128_is_zero(x) { return f128_an_inf(f128_neg_of(x)) }
    if f128_is_inf(x) { return f128_neg_of(x) ? f128_a_nan() : x }
    if !f128_neg_of(x) {
        if f128_cmp(x, f128(1756 as i64)) > 0 { return f128_an_inf(false) }
        return f128_of_w(f128_w_exp(f128_w_lgamma(f128_w(x))))
    }
    if f128_w_whole(x) { return f128_a_nan() }
    let neg = f128_w_odd(f128_whole(x, 1))
    if f128_cmp(x, f128(-1800 as i64)) < 0 { return f128_a_zero(neg) }
    let z = f128_w_sub(f128_w_one(), f128_w(x))
    let r = f128_w_exp(f128_w_sub(f128_w_reflect(x), f128_w_lgamma(z)))
    return f128_of_w((f128_w){neg, r.e, r.hi, r.lo})
}

extend f128 {
    let lgamma():Self { lgamma(self) }
    let tgamma():Self { tgamma(self) }
}

// ---------- C's long double (#843) ----------

// An f128 and a clongdouble, C's long double of the platform's size, do
// not mix: each is made of the other only so, by C's frexpl and ldexpl.
let frexpl(x:clongdouble, e:i32^):clongdouble
let ldexpl(x:clongdouble, e:i32):clongdouble

// an f128 of a long double, exactly: the platform's 53, 64 or 113 bits
// all fit
let f128(q:clongdouble):f128 {
    let zero:clongdouble = 0
    if q != q { return f128_a_nan() }
    if q == zero { return f128_a_zero((1 as clongdouble) / q < zero) }
    let neg = q < zero
    let a:clongdouble = neg ? -q : q
    if a - a != zero { return f128_an_inf(neg) }       // an infinity less itself is a NaN
    var e:i32 = 0
    let m:clongdouble = frexpl(a, &e)                  // from 1/2 to 1
    let sig:u128 = ldexpl(m, 113) as u128
    return f128(neg ? -1 : 1, (e as i64) - 113, sig as i128)
}

extend f128 {
    // a long double of it, the nearest the platform holds: its
    // significand made one, the platform's rounding, and moved by its
    // power of 2
    let clongdouble:clongdouble {
        let zero:clongdouble = 0
        if f128_is_nan(self) { return zero / zero }
        let neg = f128_neg_of(self)
        let one:clongdouble = neg ? -1 : 1
        if f128_is_inf(self) { return one / zero }
        if f128_is_zero(self) { return neg ? -zero : zero }
        let r:clongdouble = ldexpl(f128_sig(self) as clongdouble, f128_pow(self) as i32)
        return neg ? -r : r
    }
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

// ---------- cf128's functions (#837) ----------

// The functions of the mathematics of a cf128, with no import: each part
// is reckoned in f128's working number of 256 bits (#835), by a formula
// that takes no bits of it where two numbers all but cancel, and rounded
// once. So each part is the nearest f128 to what it is exactly, but
// where that lies within 2^-120 of the middle of two f128s. They were
// CBF's, with #import <BigNum>, each part to 180 bits (#833).
//
// A zero's sign is kept by the functions' symmetry, as it was. Of a
// conjugate each gives its value's conjugate, so of an imaginary part of
// -0.0 it is its value at +0.0, conjugated: sqrt of (-4.0-0.0.i) is
// (0.0-2.0.i), below the cut. And an odd function of a real part of -0.0
// is its value at +0.0 with the real part's sign turned.

// two working numbers, the parts of a result
struct cf128_w {
    re: f128_w
    im: f128_w
}

// the nearest f128 to a working number, a zero's sign plus
let cf128_w_part(a:f128_w):f128 { a.hi == 0 ? f128_a_zero(false) : f128_of_w(a) }
// a with the sign that neg says
let cf128_w_signed(a:f128_w, neg:bool):f128_w { (f128_w){neg, a.e, a.hi, a.lo} }
// whether a is below b
let cf128_w_less(a:f128_w, b:f128_w):bool {
    let d = f128_w_sub(a, b)
    return d.neg && d.hi != 0
}
// whether a, 0 or more, is below k / 2^down, k a small whole number
let cf128_w_under(a:f128_w, k:i64, down:i64):bool {
    if a.hi == 0 { return true }
    if a.e + 256 + down > 40 { return false }
    return f128_w_near(f128_w_scale(a, down)) < k
}

// a number past any f128 by far, 2^(2^46), which no product with an
// f128 brings back: e to the |x| of an x of 2^20 and more
let cf128_w_huge():f128_w { (f128_w){false, 70368744177664, (1 as u128) << 127, 0} }

// e to the x, sinh and cosh of x, the sine and the cosine of x, x a
// finite f128
let cf128_w_exp(x:f128):f128_w {
    if f128_is_zero(x) { return f128_w_one() }
    if f128_w_high(x) < 20 { return f128_w_exp(f128_w(x)) }
    return f128_neg_of(x) ? (f128_w){false, -70368744178174, (1 as u128) << 127, 0} : cf128_w_huge()
}
let cf128_w_sinh(x:f128):f128_w {
    if f128_is_zero(x) { return f128_w_zero() }
    let a = f128_w_abs(f128_w(x))
    var r = cf128_w_huge()
    if f128_w_high(x) < 20 {
        if a.e + 256 > -2 {
            let e = f128_w_exp(a)
            r = f128_w_scale(f128_w_sub(e, f128_w_div(f128_w_one(), e)), -1)
        } else {
            let t = f128_w_expm1(a)
            r = f128_w_scale(f128_w_add(t, f128_w_div(t, f128_w_add(t, f128_w_one()))), -1)
        }
    }
    return cf128_w_signed(r, f128_neg_of(x))
}
let cf128_w_cosh(x:f128):f128_w {
    if f128_is_zero(x) { return f128_w_one() }
    if f128_w_high(x) >= 20 { return cf128_w_huge() }
    let e = f128_w_exp(f128_w_abs(f128_w(x)))
    return f128_w_scale(f128_w_add(e, f128_w_div(f128_w_one(), e)), -1)
}
let cf128_w_sin(x:f128):f128_w {
    if f128_is_zero(x) { return f128_w_zero() }
    let v = f128_w_wave(0, x)
    return cf128_w_signed(v, f128_neg_of(x) != v.neg)
}
let cf128_w_cos(x:f128):f128_w { f128_is_zero(x) ? f128_w_one() : f128_w_wave(1, x) }

// the angle of the point (x, y), from -pi to pi, with y's sign: of a y
// that is 0 it is 0 right of 0 and at it, and pi left
let cf128_w_atan2(y:f128_w, x:f128_w):f128_w {
    let pi = f128_w_scale(f128_w_pio2(), 1)
    if y.hi == 0 { return x.neg && x.hi != 0 ? pi : f128_w_zero() }
    var r = f128_w_pio2()
    if x.hi != 0 {
        r = f128_w_atan(f128_w_div(f128_w_abs(y), f128_w_abs(x)))
        if x.neg { r = f128_w_sub(pi, r) }
    }
    return cf128_w_signed(r, y.neg)
}

// e to the z: e to the real part, times the cosine and the sine of the
// imaginary one
let cf128_w_exp_of(a:f128, b:f128):cf128_w {
    let e = cf128_w_exp(a)
    return (cf128_w){f128_w_mul(e, cf128_w_cos(b)), f128_w_mul(e, cf128_w_sin(b))}
}

// the logarithm, of a z that is no 0: half of that of a² + b², and the
// angle. Where the greater part m is from a half to 2, a² + b² is by 1,
// and it is log1p of (m - 1)(m + 1) + n², each of the two exact, so
// that what cancels takes no bits
let cf128_w_log_of(a:f128, b:f128):cf128_w {
    let wa = f128_w(a)
    let wb = f128_w(b)
    let great = f128_cmp(f128_w_size(a), f128_w_size(b)) >= 0
    let m = f128_w_abs(great ? wa : wb)
    let n = f128_w_abs(great ? wb : wa)
    let one = f128_w_one()
    var re = f128_w_zero()
    if m.e + 256 >= 0 && m.e + 256 <= 1 {
        re = f128_w_log1p(f128_w_add(f128_w_mul(f128_w_sub(m, one), f128_w_add(m, one)), f128_w_mul(n, n)))
    } else {
        re = f128_w_log(f128_w_add(f128_w_mul(m, m), f128_w_mul(n, n)))
    }
    return (cf128_w){f128_w_scale(re, -1), cf128_w_atan2(wb, wa)}
}

// the square root, right of the cut or on it: s is the root of half of
// |z| + |a|, and the other part |b| / 2s
let cf128_w_sqrt_of(a:f128, b:f128):cf128_w {
    let wa = f128_w(a)
    let wb = f128_w(b)
    let left = wa.neg && wa.hi != 0
    var s = f128_w_sqrt(f128_w_abs(wa))
    var t = f128_w_zero()
    if wb.hi != 0 {
        let h = f128_w_sqrt(f128_w_add(f128_w_mul(wa, wa), f128_w_mul(wb, wb)))
        s = f128_w_sqrt(f128_w_scale(f128_w_add(h, f128_w_abs(wa)), -1))
        t = f128_w_div(f128_w_abs(wb), f128_w_scale(s, 1))
    }
    return left ? (cf128_w){t, cf128_w_signed(s, wb.neg)} : (cf128_w){s, cf128_w_signed(t, wb.neg)}
}

// the sine and the cosine: sin a cosh b + i cos a sinh b, and cos a cosh
// b - i sin a sinh b; the tangent over cos²a + sinh²b, a sum of two that
// are 0 and more
let cf128_w_sin_of(a:f128, b:f128):cf128_w {
    (cf128_w){f128_w_mul(cf128_w_sin(a), cf128_w_cosh(b)), f128_w_mul(cf128_w_cos(a), cf128_w_sinh(b))}
}
let cf128_w_cos_of(a:f128, b:f128):cf128_w {
    (cf128_w){f128_w_mul(cf128_w_cos(a), cf128_w_cosh(b)), f128_w_neg(f128_w_mul(cf128_w_sin(a), cf128_w_sinh(b)))}
}
let cf128_w_tan_of(a:f128, b:f128):cf128_w {
    let s = cf128_w_sin(a)
    let c = cf128_w_cos(a)
    let sh = cf128_w_sinh(b)
    let ch = cf128_w_cosh(b)
    let d = f128_w_add(f128_w_mul(c, c), f128_w_mul(sh, sh))
    return (cf128_w){f128_w_div(f128_w_mul(s, c), d), f128_w_div(f128_w_mul(sh, ch), d)}
}

// the angles whose sine and whose cosine is z, x and y its parts'
// magnitudes: the real part of the one, or of the other where cosine,
// and the imaginary part's magnitude, which they share. Hull, Fairgrieve
// and Tang's way: r and s are z's distances from -1 and from 1, A half
// of their sum and B x / A; the angle is that of B, and the imaginary
// part acosh(A), each by a form that loses no bits where B is by 1 or
// A by 1
let cf128_w_arc(x:f128_w, y:f128_w, cosine:bool):cf128_w {
    let one = f128_w_one()
    let xp1 = f128_w_add(x, one)
    let xm1 = f128_w_sub(x, one)
    let below = xm1.neg && xm1.hi != 0                  // x below 1
    let y2 = f128_w_mul(y, y)
    let r = f128_w_sqrt(f128_w_add(f128_w_mul(xp1, xp1), y2))
    let s = f128_w_sqrt(f128_w_add(f128_w_mul(xm1, xm1), y2))
    let a = f128_w_scale(f128_w_add(r, s), -1)
    let b = f128_w_div(x, a)
    let near = f128_w_div(y2, f128_w_add(r, xp1))       // y² / (r + x + 1)
    let far = f128_w_add(s, f128_w_abs(xm1))            // s + |x - 1|
    var re = f128_w_zero()
    if cf128_w_under(b, 657, 10) {                      // B below 0.64: of B itself
        let c = f128_w_cathetus(b)
        if cosine {
            re = b.hi == 0 ? f128_w_pio2() : f128_w_atan(f128_w_div(c, b))
        } else {
            re = f128_w_atan(f128_w_div(b, c))
        }
    } else {
        let apx = f128_w_add(a, x)
        var root = f128_w_zero()                        // the root of 1 - B², times A
        if below || xm1.hi == 0 {
            root = f128_w_sqrt(f128_w_scale(f128_w_mul(apx, f128_w_add(near, far)), -1))
        } else {
            root = f128_w_mul(y, f128_w_sqrt(f128_w_scale(f128_w_add(f128_w_div(apx, f128_w_add(r, xp1)), f128_w_div(apx, far)), -1)))
        }
        if cosine {
            re = f128_w_atan(f128_w_div(root, x))
        } else {
            re = root.hi == 0 ? f128_w_pio2() : f128_w_atan(f128_w_div(x, root))
        }
    }
    var im = f128_w_zero()
    if cf128_w_under(a, 3, 1) {                         // A below 1.5: of A - 1
        let am1 = f128_w_scale(f128_w_add(near, below ? f128_w_div(y2, far) : far), -1)
        im = f128_w_log1p(f128_w_add(am1, f128_w_sqrt(f128_w_mul(am1, f128_w_add(a, one)))))
    } else {
        im = f128_w_log(f128_w_add(a, f128_w_sqrt(f128_w_mul(f128_w_sub(a, one), f128_w_add(a, one)))))
    }
    return (cf128_w){re, im}
}

// atanh of z, its real part's magnitude and its imaginary part: a
// quarter of log1p of 4x / ((1 - x)² + y²), x the real part's
// magnitude, and half of the angle of (1 - x)(1 + x) - y² and 2y, 1 - x
// exact. At 1 the real part is huge
let cf128_w_atanh(x:f128_w, y:f128_w):cf128_w {
    let one = f128_w_one()
    let om = f128_w_sub(one, x)
    let y2 = f128_w_mul(y, y)
    let den = f128_w_add(f128_w_mul(om, om), y2)
    var re = cf128_w_huge()
    if den.hi != 0 { re = f128_w_scale(f128_w_log1p(f128_w_div(f128_w_scale(x, 2), den)), -2) }
    let d = f128_w_sub(f128_w_mul(om, f128_w_add(one, x)), y2)
    return (cf128_w){re, f128_w_scale(cf128_w_atan2(f128_w_scale(y, 1), d), -1)}
}

// the function of the number f of (a + b.i): 0 exp, 1 log, 2 sqrt, 3 sin,
// 4 cos, 5 tan, 6 asin, 7 acos, 8 atan, 9 sinh, 10 cosh, 11 tanh, 12
// asinh, 13 acosh, 14 atanh. A zero is read with no sign
let cf128_at(f:i64, a:f128, b:f128):cf128 {
    let nan:cf128 = {f128_a_nan(), f128_a_nan()}
    let zero = f128_a_zero(false)
    let inf = f128_an_inf(false)
    let na = f128_neg_of(a) && !f128_is_zero(a)
    let nb = f128_neg_of(b) && !f128_is_zero(b)
    let ia = f128_is_inf(a)
    let ib = f128_is_inf(b)
    if f128_is_nan(a) || f128_is_nan(b) || ia || ib {
        // an infinity and a NaN: a NaN of both parts, but these
        if (f == 6 || f == 14) && f128_is_zero(a) { return (cf128){zero, f128_a_nan()} }
        if f128_is_nan(a) || f128_is_nan(b) { return nan }
        if f == 0 && !ib {
            if na { return (cf128){zero, zero} }
            if f128_is_zero(b) { return (cf128){inf, zero} }
            return (cf128){f128_an_inf(cf128_w_cos(b).neg), f128_an_inf(cf128_w_sin(b).neg)}
        }
        if f == 1 { return (cf128){inf, atan2(b, a)} }
        if f == 2 {
            if ib { return (cf128){inf, f128_an_inf(nb)} }
            return na ? (cf128){zero, f128_an_inf(nb)} : (cf128){inf, zero}
        }
        if f == 5 && ib && !ia { return (cf128){zero, f128(nb ? -1 as i64 : 1 as i64)} }
        if f == 11 && ia && !ib { return (cf128){f128(na ? -1 as i64 : 1 as i64), zero} }
        return nan
    }
    let x = f128_w_abs(f128_w(a))
    let y = f128_w_abs(f128_w(b))
    var w = (cf128_w){f128_w_zero(), f128_w_zero()}
    if f == 0 { w = cf128_w_exp_of(a, b) }
    if f == 1 {
        if f128_is_zero(a) && f128_is_zero(b) { return (cf128){f128_an_inf(true), zero} }
        w = cf128_w_log_of(a, b)
    }
    if f == 2 { w = cf128_w_sqrt_of(a, b) }
    if f == 3 { w = cf128_w_sin_of(a, b) }
    if f == 4 { w = cf128_w_cos_of(a, b) }
    if f == 5 { w = cf128_w_tan_of(a, b) }
    if f == 6 {                                         // asin: its parts' signs are z's
        let t = cf128_w_arc(x, y, false)
        w = (cf128_w){cf128_w_signed(t.re, na), cf128_w_signed(t.im, nb)}
    }
    if f == 7 || f == 13 {                              // acos: left of 0 pi less it, and the imaginary part against z's
        let t = cf128_w_arc(x, y, true)
        let p = na ? f128_w_sub(f128_w_scale(f128_w_pio2(), 1), t.re) : t.re
        w = f == 7 ? (cf128_w){p, cf128_w_signed(t.im, !nb)} : (cf128_w){t.im, cf128_w_signed(p, nb)}   // acosh is acos turned a quarter
    }
    if f == 8 {                                         // atan(z) is atanh(iz) turned back
        let t = cf128_w_atanh(y, f128_w(a))
        w = (cf128_w){t.im, cf128_w_signed(t.re, nb)}
    }
    if f == 9 { w = (cf128_w){f128_w_mul(cf128_w_sinh(a), cf128_w_cos(b)), f128_w_mul(cf128_w_cosh(a), cf128_w_sin(b))} }
    if f == 10 { w = (cf128_w){f128_w_mul(cf128_w_cosh(a), cf128_w_cos(b)), f128_w_mul(cf128_w_sinh(a), cf128_w_sin(b))} }
    if f == 11 {                                        // tanh(z) is tan(iz) turned back
        let t = cf128_w_tan_of(b, a)
        w = (cf128_w){t.im, t.re}
    }
    if f == 12 {                                        // asinh(z) is asin(iz) turned back
        let t = cf128_w_arc(y, x, false)
        w = (cf128_w){cf128_w_signed(t.im, na), cf128_w_signed(t.re, nb)}
    }
    if f == 14 {
        let t = cf128_w_atanh(x, f128_w(b))
        w = (cf128_w){cf128_w_signed(t.re, na), t.im}
    }
    return (cf128){cf128_w_part(w.re), cf128_w_part(w.im)}
}

// the function f of z, a zero's sign kept: odd says that f(-z) is -f(z)
let cf128_fn(f:i64, odd:bool, z:cf128):cf128 {
    let down = f128_is_zero(z.imag) && f128_neg_of(z.imag)
    let left = odd && f128_is_zero(z.real) && f128_neg_of(z.real)
    let zero = f128_a_zero(false)
    var w = cf128_at(f, f128_is_zero(z.real) ? zero : z.real, f128_is_zero(z.imag) ? zero : z.imag)
    if down { w = (cf128){w.real, f128_w_flip(w.imag)} }
    if left { w = (cf128){f128_w_flip(w.real), w.imag} }
    return w
}

let exp(z:cf128):cf128 { cf128_fn(0, false, z) }
let log(z:cf128):cf128 { cf128_fn(1, false, z) }
let sqrt(z:cf128):cf128 { cf128_fn(2, false, z) }
let sin(z:cf128):cf128 { cf128_fn(3, true, z) }
let cos(z:cf128):cf128 { cf128_fn(4, false, z) }
let tan(z:cf128):cf128 { cf128_fn(5, true, z) }
let asin(z:cf128):cf128 { cf128_fn(6, true, z) }
let acos(z:cf128):cf128 { cf128_fn(7, false, z) }
let atan(z:cf128):cf128 { cf128_fn(8, true, z) }
let sinh(z:cf128):cf128 { cf128_fn(9, true, z) }
let cosh(z:cf128):cf128 { cf128_fn(10, false, z) }
let tanh(z:cf128):cf128 { cf128_fn(11, true, z) }
let asinh(z:cf128):cf128 { cf128_fn(12, true, z) }
let acosh(z:cf128):cf128 { cf128_fn(13, false, z) }
let atanh(z:cf128):cf128 { cf128_fn(14, true, z) }

// the angle of z, an f128's atan2 of its parts
let arg(z:cf128):f128 { atan2(z.imag, z.real) }

extend cf128 {
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let sqrt():Self { sqrt(self) }
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let arg():f128 { arg(self) }
}

// ---------- cf128's pow (#842) ----------

// z to the w with no import, each part of the working number and rounded
// once, where it was CBF's with #import <BigNum> (#833): e^(w log z),
// whose real part r = wr log|z| - wi arg z is its size and whose
// imaginary part theta = wr arg z + wi log|z| its angle. As CBF's, a zero
// is read with no sign, a zero part is +0.0, and an infinity or a NaN on
// either side makes a NaN; where z is on an axis or a diagonal and w is
// real the angle is counted in eighths of a turn in integers, so that
// (-1) ** 0.5 is i and (1 + i) ** 2 is 2i exactly.

// half of pi in two: its top 192 bits, of which a whole number of 60 bits
// times it is exact, and what is left; and the root of a half
let cf128_w_pio2a():f128_w { f128_w_bits(-255, 0xC90FDAA22168C234, 0xC4C6628B80DC1CD1, 0x29024E088A67CC74, 0) }
let cf128_w_pio2b():f128_w { f128_w_bits(-453, 0x82EFA98EC4E6C894, 0x52821E638D01377B, 0xE5466CF34E90C6CC, 0x0AC29B7C97C50DD3) }
let cf128_w_root_half():f128_w { f128_w_bits(-256, 0xB504F333F9DE6484, 0x597D89B3754ABE9F, 0x1D6F60BA893BA84C, 0xED17AC8583339915) }

// the cosine and the sine of q quarter turns and r, r from -0.8 to 0.8
let cf128_w_turn(q:i64, r:f128_w):cf128_w {
    let c = f128_w_cos(r)
    let s = f128_w_sin(r)
    let k:i64 = ((q % 4) + 4) % 4
    if k == 0 { return (cf128_w){c, s} }
    if k == 1 { return (cf128_w){f128_w_neg(s), c} }
    if k == 2 { return (cf128_w){f128_w_neg(c), f128_w_neg(s)} }
    return (cf128_w){s, f128_w_neg(c)}
}

// |t| less its whole quarter turns, as f128_w_turns, of a working number
// of 2^60 and more: t is M * 2^E, M of 256 bits, and the window of 2 / pi's
// bits from the place E - 1 is of 640, M times it cut to 640 bits; its
// low 257 are not sure, and 381 are left
let cf128_w_turns(t:f128_w, turns:i64^):f128_w {
    let first:i64 = t.e - 2
    var w:[u64](10) = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0]    // the window, its low word first
    for k in 0..<10 {
        let b:i64 = first + 64 * (9 - k)
        if b > -64 {
            let at:i64 = b >= 0 ? b / 64 : -1
            let sh:i64 = b - 64 * at
            w[k] = f128_w_two_over_pi(at) << sh
            if sh > 0 { w[k] |= f128_w_two_over_pi(at + 1) >> (64 - sh) }
        }
    }
    let m:[u64](4) = [t.lo as u64, (t.lo >> 64) as u64, t.hi as u64, (t.hi >> 64) as u64]
    var p:[u64](10) = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0]    // M times the window, mod 2^640
    for j in 0..<4 {
        var carry:u128 = 0
        var i:i64 = 0
        while i + j < 10 {
            let s:u128 = (w[i] as u128) * (m[j] as u128) + (p[i + j] as u128) + carry
            p[i + j] = s as u64
            carry = s >> 64
            i += 1
        }
    }
    var q:i64 = (p[9] >> 62) as i64
    p[9] &= 0x3fffffffffffffff
    var below = false
    if (p[9] >> 61) == 1 {                              // a half and more: one more turn, less what is left to it
        q += 1
        below = true
        var c:u64 = 1
        for i in 0..<10 {
            p[i] = ~p[i] + c
            if p[i] != 0 { c = 0 }
        }
        p[9] &= 0x3fffffffffffffff
    }
    turns^ = q & 3
    var u:i64 = 9
    while u > 0 && p[u] == 0 { u -= 1 }
    if p[u] == 0 { return f128_w_zero() }
    let p1:u64 = u >= 1 ? p[u - 1] : 0
    let p2:u64 = u >= 2 ? p[u - 2] : 0
    let p3:u64 = u >= 3 ? p[u - 3] : 0
    let p4:u64 = u >= 4 ? p[u - 4] : 0
    var h:u128 = ((p[u] as u128) << 64) | (p1 as u128)
    var l:u128 = ((p2 as u128) << 64) | (p3 as u128)
    let up:i64 = 127 - f128_top(h)
    if up > 0 {
        h = (h << up) | (l >> (128 - up))
        l = l << up
        if up > 64 {
            l |= (p4 as u128) << (up - 64)
        } else {
            l |= (p4 as u128) >> (64 - up)
        }
    }
    let f:f128_w = (f128_w){below, 64 * (u - 3) - 638 - up, h, l}
    return f128_w_mul(f, f128_w_pio2())
}

// the cosine and the sine of an angle below 2^250 in size: its whole
// quarter turns k taken off, half of pi in two parts below 2^60, and 2 /
// pi's bits past it, so that what is left, from -pi/4 to pi/4, is as good
// as the angle was
let cf128_w_angle(t:f128_w):cf128_w {
    if t.hi == 0 { return (cf128_w){f128_w_one(), f128_w_zero()} }
    if t.e + 256 > 60 {
        var q:i64 = 0
        let r = cf128_w_turns(f128_w_abs(t), &q)
        let cs = cf128_w_turn(q, r)
        return t.neg ? (cf128_w){cs.re, f128_w_neg(cs.im)} : cs
    }
    let k:i64 = f128_w_near(f128_w_div(t, f128_w_pio2()))
    var r = t
    if k != 0 {
        let n = f128_w_of(k)
        r = f128_w_sub(f128_w_sub(t, f128_w_mul(cf128_w_pio2a(), n)), f128_w_mul(cf128_w_pio2b(), n))
    }
    return cf128_w_turn(k, r)
}

// the cosine and the sine of x times e eighths of a turn, x a finite f128
// and e from -4 to 4, no 0: x * |e| = v * 2^p, v whole; its whole eighths mod 8
// and its fraction, exact, the fraction's angle from -1/16 of a turn to
// 1/16 and the rest by eighths: an even count of them is quarter turns,
// exact, and an odd one a quarter turn and an eighth, by the root of a
// half
let cf128_w_eighths(x:f128, e:i64):cf128_w {
    if f128_is_zero(x) { return (cf128_w){f128_w_one(), f128_w_zero()} }
    let v:u128 = f128_sig(x) * ((e < 0 ? 0 - e : e) as u128)
    let p:i64 = f128_pow(x)
    var n:i64 = 0                                       // whole eighths, mod 8
    var frac = f128_w_zero()                            // and what is left, from 0 to 1
    if p >= 0 {
        n = p >= 3 ? 0 : ((v << p) & 7) as i64
    } else if p > -128 {
        let q:i64 = 0 - p
        n = ((v >> q) & 7) as i64
        frac = f128_w_make(false, p, 0, v & (((1 as u128) << q) - 1))
    } else {
        frac = f128_w_make(false, p, 0, v)
    }
    if f128_neg_of(x) != (e < 0) {                      // -(n + f) is (8 - n - 1) + (1 - f), or 8 - n of a whole one
        if frac.hi == 0 {
            n = (8 - n) % 8
        } else {
            n = (15 - n) % 8
            frac = f128_w_sub(f128_w_one(), frac)
        }
    }
    let half = f128_w_scale(f128_w_one(), -1)
    if !cf128_w_less(frac, half) {                      // a half and more: one more eighth, less what is left to it
        n = (n + 1) % 8
        frac = f128_w_sub(frac, f128_w_one())
    }
    let eighth = f128_w_scale(f128_w_pio2(), -1)        // pi / 4
    let t = cf128_w_turn(n / 2, f128_w_mul(frac, eighth))
    if (n & 1) == 0 { return t }
    let h = cf128_w_root_half()                         // times (1 + i) / root 2: an eighth of a turn more
    return (cf128_w){f128_w_mul(f128_w_sub(t.re, t.im), h), f128_w_mul(f128_w_add(t.re, t.im), h)}
}

// e to r times (c, s), each part: past any f128 an infinity of its sign, a
// zero part 0
let cf128_w_scaled(r:f128_w, cs:cf128_w):cf128 {
    if r.hi != 0 && !r.neg && r.e + 256 > 14 {           // r above 16384
        return (cf128){cs.re.hi == 0 ? f128_a_zero(false) : f128_an_inf(cs.re.neg), cs.im.hi == 0 ? f128_a_zero(false) : f128_an_inf(cs.im.neg)}
    }
    if r.hi != 0 && r.neg && r.e + 256 > 14 { return (cf128){f128_a_zero(false), f128_a_zero(false)} }
    let m = f128_w_exp(r)
    return (cf128){cf128_w_part(f128_w_mul(m, cs.re)), cf128_w_part(f128_w_mul(m, cs.im))}
}

// z to the w
let pow(z:cf128, w:cf128):cf128 {
    let nan:cf128 = {f128_a_nan(), f128_a_nan()}
    let one:cf128 = {f128(1 as i64), f128_a_zero(false)}
    let zero:cf128 = {f128_a_zero(false), f128_a_zero(false)}
    if f128_exp_of(z.real) == 0x7fff || f128_exp_of(z.imag) == 0x7fff || f128_exp_of(w.real) == 0x7fff || f128_exp_of(w.imag) == 0x7fff { return nan }
    let a = f128_is_zero(z.real) ? f128_a_zero(false) : z.real
    let b = f128_is_zero(z.imag) ? f128_a_zero(false) : z.imag
    let wr = f128_is_zero(w.real) ? f128_a_zero(false) : w.real
    let wi = f128_is_zero(w.imag) ? f128_a_zero(false) : w.imag
    if f128_is_zero(wr) && f128_is_zero(wi) { return one }
    if f128_is_zero(a) && f128_is_zero(b) {             // 0 to the w: 0 where w's real part is above 0
        if f128_neg_of(wr) || f128_is_zero(wr) { return f128_is_zero(wi) ? (cf128){f128_an_inf(false), f128_a_zero(false)} : nan }
        return zero
    }
    let l = cf128_w_log_of(a, b)                        // log|z| and arg z
    let ww = f128_w(wr)
    let wv = f128_w(wi)
    let r = f128_w_sub(f128_w_mul(ww, l.re), f128_w_mul(wv, l.im))
    // on an axis or a diagonal, of a real w, and of any w where z is 1, -1,
    // i or -i, whose log|z| is 0: the angle, wr arg z, in eighths of a turn,
    // arg z being from -pi to pi
    var e:i64 = 9
    let unit = (f128_is_zero(b) && f128_cmp(f128_w_size(a), f128(1 as i64)) == 0) || (f128_is_zero(a) && f128_cmp(f128_w_size(b), f128(1 as i64)) == 0)
    if f128_is_zero(wi) || unit {
        if f128_is_zero(b) { e = f128_neg_of(a) ? 4 : 0 }
        if f128_is_zero(a) { e = f128_neg_of(b) ? -2 : 2 }
        if !f128_is_zero(a) && !f128_is_zero(b) && f128_cmp(f128_w_size(a), f128_w_size(b)) == 0 {
            e = f128_neg_of(a) ? (f128_neg_of(b) ? -3 : 3) : (f128_neg_of(b) ? -1 : 1)
        }
    }
    if e == 0 { return cf128_w_scaled(r, (cf128_w){f128_w_one(), f128_w_zero()}) }
    if e != 9 { return cf128_w_scaled(r, cf128_w_eighths(wr, e)) }
    let t = f128_w_add(f128_w_mul(ww, l.im), f128_w_mul(wv, l.re))
    if t.hi != 0 && t.e + 256 > 250 { return nan }     // an angle past 2^250, of which no bit is known
    return cf128_w_scaled(r, cf128_w_angle(t))
}
let pow(z:cf128, x:f128):cf128 { pow(z, (cf128){x, f128_a_zero(false)}) }
let pow(x:f128, w:cf128):cf128 { pow((cf128){x, f128_a_zero(false)}, w) }

extend cf128 {
    let pow(w:Self):Self { pow(self, w) }

    // z ** w, pow's: a cf128, an f128, an i64 or an f64 on either side
    static let **(a:Self, b:Self):Self { pow(a, b) }
    static let **(a:Self, b:f128):Self { pow(a, b) }
    static let **(a:f128, b:Self):Self { pow(a, b) }
    static let **(a:Self, b:i64):Self { pow(a, f128(b)) }
    static let **(a:i64, b:Self):Self { pow(f128(a), b) }
    static let **(a:Self, b:f64):Self { pow(a, f128(b)) }
    static let **(a:f64, b:Self):Self { pow(f128(a), b) }
}

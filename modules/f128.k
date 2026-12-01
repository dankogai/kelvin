// modules/f128.k - IEEE 754's binary128 (#811), the prelude's: a floating-point
// number of 113 bits of significand and 15 of exponent, the same bits on
// every platform, written in Kelvin alone, in integer arithmetic. C's own
// 128-bit float is not asked: Apple's clang has none, and C's long double
// is another size on each platform (clongdouble, #810).
// Built by kelvinc --prelude into f128.kh and an object that libkelvin
// holds; a program that names f128 or float128 has it with no import.
//
//     let x = f128("0.1")                         // the nearest f128 to a tenth
//     println(x, " ", f128(3), " ", x < f128(1))  // 0.1 3.0 true
//     println(x.f64, " ", f128(1.5).i64)          // 0.10000000000000001 1
//
// An f128 is a plain value of 16 bytes, two u64s, lo the low half: on a
// little-endian machine its bytes are those of C's _Float128, where C has
// one. Every result is the nearest f128, a tie to the even one. Its text
// is every digit, 36 of them, as an f64's is its 17, read and written
// exactly by the prelude's BigInt.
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

// ---------- what it has ----------

extend f128 {
    // the three every number of the family has (#596)
    static let zero:Self = {0, 0}
    static let infinity:Self = {0, 0x7fff000000000000}
    static let nan:Self = {0, 0x7fff800000000000}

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

    // a NaN equals nothing and has no order; -0.0 equals 0.0
    static let ==(a:Self, b:Self):bool { f128_cmp(a, b) == 0 }
    static let !=(a:Self, b:Self):bool { f128_cmp(a, b) != 0 }
    static let <(a:Self, b:Self):bool { f128_cmp(a, b) == -1 }
    static let >(a:Self, b:Self):bool { f128_cmp(a, b) == 1 }
    static let <=(a:Self, b:Self):bool { f128_cmp(a, b) == -1 || f128_cmp(a, b) == 0 }
    static let >=(a:Self, b:Self):bool { f128_cmp(a, b) == 1 || f128_cmp(a, b) == 0 }
}

// modules/math.k - math.h and its complex counterpart, as C's math and
// cmath are (#43, #148): the functions of math.h for f64 and f32, the
// constants of each as attributes of the type, f64.pi, and complex
// numbers with arithmetic and the elementary functions, cf64 with f64
// parts and cf32 with f32 parts, named by what each part is (#818: they
// were c64 and c32), also as complexFloat64 and complexFloat32, their
// long names (#150). One of two f128s, cf128, is the f128 module's
// (#832). ci64 is a
// Gaussian integer, a complex number of two i64s (#819), complexInt64 by
// its long name: + - * are exact, a / b is cut toward zero in each part,
// as an integer's quotient is, a % b is what that leaves, and gcd(a, b)
// is Euclid's, by the nearest quotient. n.i of an i64 is ci64(0, n).
// ci128 (#830) is the same of two i128s, complexInt128 by its long name.
//
//     #import <math>
//     let z:cf64 = cf64(1.0, 2.0)                  // or complexFloat64(1.0, 2.0)
//     let w:cf64 = exp(z) * z + 1.0
//     println(`${w} ${abs(w)} ${f64.pi.sin()} ${1.0.i}`)
//
// The functions overload C's own of the same name (#41): sin(z) of a
// cf64 is this file's, sin(x) of an f64 is math.h's, sin(x) of an
// f32 sinf's. Each is a method too, x.sin(), z.sin(), which says which
// where it matters, and x.i is x rotated a quarter turn, cf64(0.0, x). The operators
// are Kelvin's (#42), in extend blocks with Self (#135, #140). C99's
// _Complex is not used. The inverse functions
// take their principal values, with C99's branch cuts and its signs of
// zero on them. The elementary functions keep their accuracy near 0, ±1
// and ±i, and none of their steps overflows or loses bits where the
// result does not, up to parts of DBL_MAX; division overflows where C's
// does. The special values of C99's Annex G for infinities and NaNs are
// not attempted, except for sqrt and division by an infinity.
#import <math.h> as C
#import <float.h> as C

// C's own functions of math.h, declared (#41, #148): a number reaches them
// also where only C sees its type, as in tanh(atof(s)), and an f32 its
// f32 kind, sinf, through the overloads below
let exp(x:f64):f64
let log(x:f64):f64
let sqrt(x:f64):f64
let sin(x:f64):f64
let cos(x:f64):f64
let tan(x:f64):f64
let sinh(x:f64):f64
let cosh(x:f64):f64
let tanh(x:f64):f64
let asin(x:f64):f64
let acos(x:f64):f64
let atan(x:f64):f64
let asinh(x:f64):f64
let acosh(x:f64):f64
let atanh(x:f64):f64
let exp2(x:f64):f64
let expm1(x:f64):f64
let log2(x:f64):f64
let log10(x:f64):f64
let log1p(x:f64):f64
let cbrt(x:f64):f64
let floor(x:f64):f64
let ceil(x:f64):f64
let round(x:f64):f64
let trunc(x:f64):f64
let fabs(x:f64):f64
let erf(x:f64):f64
let erfc(x:f64):f64
let tgamma(x:f64):f64
let lgamma(x:f64):f64
let pow(x:f64, y:f64):f64
let hypot(x:f64, y:f64):f64
let atan2(x:f64, y:f64):f64
let fmod(x:f64, y:f64):f64
let fmin(x:f64, y:f64):f64
let fmax(x:f64, y:f64):f64
let copysign(x:f64, y:f64):f64
let fma(x:f64, y:f64, z:f64):f64
let expf(x:f32):f32
let logf(x:f32):f32
let sqrtf(x:f32):f32
let sinf(x:f32):f32
let cosf(x:f32):f32
let tanf(x:f32):f32
let sinhf(x:f32):f32
let coshf(x:f32):f32
let tanhf(x:f32):f32
let asinf(x:f32):f32
let acosf(x:f32):f32
let atanf(x:f32):f32
let asinhf(x:f32):f32
let acoshf(x:f32):f32
let atanhf(x:f32):f32
let exp2f(x:f32):f32
let expm1f(x:f32):f32
let log2f(x:f32):f32
let log10f(x:f32):f32
let log1pf(x:f32):f32
let cbrtf(x:f32):f32
let floorf(x:f32):f32
let ceilf(x:f32):f32
let roundf(x:f32):f32
let truncf(x:f32):f32
let fabsf(x:f32):f32
let erff(x:f32):f32
let erfcf(x:f32):f32
let tgammaf(x:f32):f32
let lgammaf(x:f32):f32
let powf(x:f32, y:f32):f32
let hypotf(x:f32, y:f32):f32
let atan2f(x:f32, y:f32):f32
let fmodf(x:f32, y:f32):f32
let fminf(x:f32, y:f32):f32
let fmaxf(x:f32, y:f32):f32
let copysignf(x:f32, y:f32):f32
let fmaf(x:f32, y:f32, z:f32):f32
let abs(n:i32):i32

// ---------- f32: the functions of math.h by the f32 kind ----------

let exp(x:f32):f32 { expf(x) }
let log(x:f32):f32 { logf(x) }
let sqrt(x:f32):f32 { sqrtf(x) }
let sin(x:f32):f32 { sinf(x) }
let cos(x:f32):f32 { cosf(x) }
let tan(x:f32):f32 { tanf(x) }
let sinh(x:f32):f32 { sinhf(x) }
let cosh(x:f32):f32 { coshf(x) }
let tanh(x:f32):f32 { tanhf(x) }
let asin(x:f32):f32 { asinf(x) }
let acos(x:f32):f32 { acosf(x) }
let atan(x:f32):f32 { atanf(x) }
let asinh(x:f32):f32 { asinhf(x) }
let acosh(x:f32):f32 { acoshf(x) }
let atanh(x:f32):f32 { atanhf(x) }
let exp2(x:f32):f32 { exp2f(x) }
let expm1(x:f32):f32 { expm1f(x) }
let log2(x:f32):f32 { log2f(x) }
let log10(x:f32):f32 { log10f(x) }
let log1p(x:f32):f32 { log1pf(x) }
let cbrt(x:f32):f32 { cbrtf(x) }
let floor(x:f32):f32 { floorf(x) }
let ceil(x:f32):f32 { ceilf(x) }
let round(x:f32):f32 { roundf(x) }
let trunc(x:f32):f32 { truncf(x) }
let fabs(x:f32):f32 { fabsf(x) }
let erf(x:f32):f32 { erff(x) }
let erfc(x:f32):f32 { erfcf(x) }
let tgamma(x:f32):f32 { tgammaf(x) }
let lgamma(x:f32):f32 { lgammaf(x) }
let pow(x:f32, y:f32):f32 { powf(x, y) }
let hypot(x:f32, y:f32):f32 { hypotf(x, y) }
let atan2(x:f32, y:f32):f32 { atan2f(x, y) }
let fmod(x:f32, y:f32):f32 { fmodf(x, y) }
let fmin(x:f32, y:f32):f32 { fminf(x, y) }
let fmax(x:f32, y:f32):f32 { fmaxf(x, y) }
let copysign(x:f32, y:f32):f32 { copysignf(x, y) }
let fma(x:f32, y:f32, z:f32):f32 { fmaf(x, y, z) }

// |x| of a float, and of an i64, as abs(n) of an i32 is C's; not llabs,
// whose long long is not int64_t everywhere
let abs(x:f64):f64 { fabs(x) }
let abs(x:f32):f32 { fabsf(x) }
let abs(n:i64):i64 { n < 0 ? -n : n }

struct cf64 {
    real: f64
    imag: f64
}

struct cf32 {
    real: f32
    imag: f32
}

// the same by their long names, as aliases (#149, #150, #818)
typealias complexFloat64 = cf64
typealias complexFloat32 = cf32

// a Gaussian integer (#819): a complex number of two i64s
struct ci64 {
    real: i64
    imag: i64
}
typealias complexInt64 = ci64

// ---------- making one ----------

let cf64(real:f64, imag:f64):cf64 { (cf64){real, imag} }
let cf64(real:f64):cf64 { (cf64){real, 0.0} }
let cf64(z:cf32):cf64 { (cf64){z.real, z.imag} }
let cf32(real:f32, imag:f32):cf32 { (cf32){real, imag} }
let cf32(real:f32):cf32 { (cf32){real, 0.0:f32} }
let cf32(z:cf64):cf32 { (cf32){f32(z.real), f32(z.imag)} }

// a ci64 of its parts, and of a complex of floats, each part as i64(x)
// gives it, toward zero; and a complex of floats of a ci64
let ci64(real:i64, imag:i64):ci64 { (ci64){real, imag} }
let ci64(real:i64):ci64 { (ci64){real, 0} }
let ci64(z:cf64):ci64 { (ci64){i64(z.real), i64(z.imag)} }
let ci64(z:cf32):ci64 { (ci64){i64(z.real), i64(z.imag)} }
let cf64(z:ci64):cf64 { (cf64){f64(z.real), f64(z.imag)} }
let cf32(z:ci64):cf32 { (cf32){f32(z.real), f32(z.imag)} }

// r (cos θ + i sin θ)
let polar(r:f64, theta:f64):cf64 { (cf64){r * cos(theta), r * sin(theta)} }
let polar(r:f32, theta:f32):cf32 { cf32(polar(f64(r), f64(theta))) }

// (real.hex imag.hex .i) of two texts (#558): each part's text carries its
// own sign, which joins them, (+0x1.8p0-0x1p+1.i); a nan has none, so a
// + is written before one
let complex_text(real:cstr, imag:cstr):String {
    var s = $"("
    s += real
    if imag[0] != '+' && imag[0] != '-' {
        s += "+"
    }
    s += imag
    s += ".i)"
    return s
}

// ---------- of text (#569) ----------

// past the spaces at text[at]
let complex_spaces(text:cstr, at:i64):i64 {
    var i:i64 = at
    while text[i] == ' ' as u8 || (text[i] >= 9 && text[i] <= 13) { i += 1 }
    return i
}

// whether the word, of small letters, is at text[at]; in either case
// where loose is true
let complex_word(text:cstr, at:i64, word:cstr, loose:bool):bool {
    var i:i64 = 0
    while word[i] != 0 {
        if text[at + i] != word[i] && !(loose && text[at + i] == word[i] - 32) { return false }
        i += 1
    }
    return true
}

// whether c is a digit, of base 16 where hex is true
let complex_digit(c:u8, hex:bool):bool {
    if c >= '0' as u8 && c <= '9' as u8 { return true }
    return hex && ((c >= 'a' as u8 && c <= 'f' as u8) || (c >= 'A' as u8 && c <= 'F' as u8))
}

// where the float at text[at] ends, as strtod reads one, so that
// f64(text) of it reads as far: a sign, then inf, infinity or nan, or 0x
// and hex digits with a point and a p exponent, or digits with a point
// and an e exponent; -1 where none is
let complex_float(text:cstr, at:i64):i64 {
    var i:i64 = at
    if text[i] == '+' as u8 || text[i] == '-' as u8 { i += 1 }
    if complex_word(text, i, "infinity", true) { return i + 8 }
    if complex_word(text, i, "inf", true) { return i + 3 }
    if complex_word(text, i, "nan", true) { return i + 3 }
    var hex = false
    if text[i] == '0' as u8 && (text[i + 1] == 'x' as u8 || text[i + 1] == 'X' as u8) {
        if complex_digit(text[i + 2], true) || (text[i + 2] == '.' as u8 && complex_digit(text[i + 3], true)) {
            hex = true
            i += 2
        }
    }
    var digits:i64 = 0
    while complex_digit(text[i], hex) {
        i += 1
        digits += 1
    }
    if text[i] == '.' as u8 {
        var j:i64 = i + 1
        while complex_digit(text[j], hex) { j += 1 }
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

// where the integer of the base at text[at] ends (#819), as i64(text,
// base) reads one: a sign, then 0x before 16's digits, 0o before 8's and
// 0b before 2's, or none, and digits of the base; -1 where no digit is.
// The n of a BigInt's text, 12n, is passed where it is no digit of the
// base (#820), so a CBI's text reads, and a ci64 of it
let complex_whole(text:cstr, at:i64, base:i64):i64 {
    var i:i64 = at
    if text[i] == '+' as u8 || text[i] == '-' as u8 { i += 1 }
    if text[i] == '0' as u8 {
        let mark:u8 = text[i + 1] | 32
        if (base == 16 && mark == 'x' as u8) || (base == 8 && mark == 'o' as u8) || (base == 2 && mark == 'b' as u8) {
            i += 2
        }
    }
    var digits:i64 = 0
    while true {
        let c:u8 = text[i]
        var v:i64 = 99
        if c >= '0' as u8 && c <= '9' as u8 { v = (c - '0' as u8) as i64 }
        if c >= 'a' as u8 && c <= 'z' as u8 { v = (c - 'a' as u8) as i64 + 10 }
        if c >= 'A' as u8 && c <= 'Z' as u8 { v = (c - 'A' as u8) as i64 + 10 }
        if v >= base { break }
        i += 1
        digits += 1
    }
    if digits == 0 { return -1 }
    return text[i] == 'n' as u8 ? i + 1 : i
}

// where the part at text[at] ends: a float's where base is 0, and an
// integer's of the base
let complex_part(text:cstr, at:i64, base:i64):i64 { base == 0 ? complex_float(text, at) : complex_whole(text, at, base) }

// past the .i at text[at], or -1 where none is; the point may be the
// number's own, which ends before at, as in 2.i
let complex_mark(text:cstr, at:i64):i64 {
    if text[at] == '.' as u8 && text[at + 1] == 'i' as u8 { return at + 2 }
    if text[at] == 'i' as u8 && text[at - 1] == '.' as u8 { return at + 1 }
    return -1
}

// where the parts of a complex number's text begin, -1 for one left
// out, whether the sign that joins them is a -, and where the text
// ends; end is -1 where the text is none
struct complex_layout {
    real: i64
    imag: i64
    negative: bool
    end: i64
}

// a+b.i at text[at]: a number, the sign that joins, a second number
// and .i, with spaces about the sign or none, 1.5 - 2.0.i; or the first
// alone, the real part, or with .i the imaginary one
let complex_body(text:cstr, at:i64, base:i64):complex_layout {
    let a = complex_part(text, at, base)
    if a < 0 { return (complex_layout){-1, -1, false, -1} }
    let alone = complex_mark(text, a)
    if alone >= 0 { return (complex_layout){-1, at, false, alone} }
    let sign:i64 = complex_spaces(text, a)
    if text[sign] != '+' as u8 && text[sign] != '-' as u8 { return (complex_layout){at, -1, false, a} }
    let second:i64 = complex_spaces(text, sign + 1)
    if text[second] == '+' as u8 || text[second] == '-' as u8 { return (complex_layout){-1, -1, false, -1} }
    let b = complex_part(text, second, base)
    if b < 0 { return (complex_layout){-1, -1, false, -1} }
    let both = complex_mark(text, b)
    if both < 0 { return (complex_layout){-1, -1, false, -1} }
    return (complex_layout){at, second, text[sign] == '-' as u8, both}
}

// the text of a complex number, all of it: z.dec's and z.hex's,
// (+1.5-2.0.i), and print's (#570), (1.5-2.0.i), with its parentheses or
// with none, a part alone, 1.5 or 2.0.i, or the text of a struct of the
// parts, which print wrote before, {real: 1.5, imag: -2.0}; spaces may come
// first and last, inside the parentheses and the braces, and about the
// sign that joins the parts. Each part is a float where base is 0, and
// an integer of the base, a ci64's (#819)
let complex_layout(text:cstr, base:i64):complex_layout {
    var i:i64 = complex_spaces(text, 0)
    if text[i] == '{' as u8 {
        i = complex_spaces(text, i + 1)
        if !complex_word(text, i, "real", false) { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i + 4)
        if text[i] != ':' as u8 { return (complex_layout){-1, -1, false, -1} }
        let real:i64 = complex_spaces(text, i + 1)
        i = complex_part(text, real, base)
        if i < 0 { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i)
        if text[i] != ',' as u8 { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i + 1)
        if !complex_word(text, i, "imag", false) { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i + 4)
        if text[i] != ':' as u8 { return (complex_layout){-1, -1, false, -1} }
        let imag:i64 = complex_spaces(text, i + 1)
        i = complex_part(text, imag, base)
        if i < 0 { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i)
        if text[i] != '}' as u8 { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i + 1)
        if text[i] != 0 { return (complex_layout){-1, -1, false, -1} }
        return (complex_layout){real, imag, false, i}
    }
    var open = false
    if text[i] == '(' as u8 {
        open = true
        i = complex_spaces(text, i + 1)
    }
    let at = complex_body(text, i, base)
    if at.end < 0 { return (complex_layout){-1, -1, false, -1} }
    i = complex_spaces(text, at.end)
    if open {
        if text[i] != ')' as u8 { return (complex_layout){-1, -1, false, -1} }
        i = complex_spaces(text, i + 1)
    }
    if text[i] != 0 { return (complex_layout){-1, -1, false, -1} }
    return (complex_layout){at.real, at.imag, at.negative, i}
}
let complex_layout(text:cstr):complex_layout { complex_layout(text, 0) }

// a complex number of its text (#569): cf64(z.dec), cf64(z.hex) and
// cf64 of what print writes, z.cstr, are z, the sign of a zero too; each part is
// read as f64(text) reads it, and a part left out is 0. Text that is no
// complex number is an error, a NaN in both parts
let cf64(text:cstr):cf64 {
    let at = complex_layout(text)
    if at.end < 0 { return (cf64){f64.nan, f64.nan} }
    var z = (cf64){0.0, 0.0}
    if at.real >= 0 {
        let real:cstr := &text[at.real]
        z.real = f64(real)
    }
    if at.imag >= 0 {
        let imag:cstr := &text[at.imag]
        z.imag = at.negative ? -f64(imag) : f64(imag)
    }
    return z
}
let cf64(text:const String^):cf64 { cf64(text^.cstr) }

// and a cf32's, each part read as f32(text) reads it
let cf32(text:cstr):cf32 {
    let at = complex_layout(text)
    if at.end < 0 { return (cf32){f32.nan, f32.nan} }
    var z = (cf32){0.0:f32, 0.0:f32}
    if at.real >= 0 {
        let real:cstr := &text[at.real]
        z.real = f32(real)
    }
    if at.imag >= 0 {
        let imag:cstr := &text[at.imag]
        z.imag = at.negative ? -f32(imag) : f32(imag)
    }
    return z
}
let cf32(text:const String^):cf32 { cf32(text^.cstr) }

// an imaginary part's digits after a -, read with no sign and then
// taken from 0 (#830): the least i64's magnitude is no i64, and read as
// one and negated it was one more than itself
let complex_minus64(imag:cstr, base:i64):i64 {
    let m:u64 = u64(imag, base)
    if m > ((1 as u64) << 63) { return i64.min }
    return ((0 as u64) - m) as i64
}

// a ci64 of its text (#819): ci64(z.dec), ci64(z.hex, 16) and ci64 of
// what print writes, z.cstr, are z; each part is read as i64(text, base)
// reads it, digits of the base, and a part left out is 0. Text that is
// no Gaussian integer is 0, as an integer has no NaN
let ci64(text:cstr, base:i64):ci64 {
    var z = (ci64){0, 0}
    if base < 2 || base > 36 { return z }
    let at = complex_layout(text, base)
    if at.end < 0 { return z }
    if at.real >= 0 {
        let real:cstr := &text[at.real]
        z.real = i64(real, base)
    }
    if at.imag >= 0 {
        let imag:cstr := &text[at.imag]
        z.imag = at.negative ? complex_minus64(imag, base) : i64(imag, base)
    }
    return z
}
let ci64(text:cstr):ci64 { ci64(text, 10) }
let ci64(text:const String^, base:i64):ci64 { ci64(text^.cstr, base) }
let ci64(text:const String^):ci64 { ci64(text^.cstr, 10) }

// ---------- arithmetic ----------

extend cf64 {
    // Self is cf64 (#140): each operator is a function of the type (#135)
    static let +(a:Self, b:Self):Self { (Self){a.real + b.real, a.imag + b.imag} }
    static let +(a:Self, b:f64):Self { (Self){a.real + b, a.imag} }
    static let +(a:f64, b:Self):Self { (Self){a + b.real, b.imag} }
    static let -(a:Self, b:Self):Self { (Self){a.real - b.real, a.imag - b.imag} }
    static let -(a:Self, b:f64):Self { (Self){a.real - b, a.imag} }
    static let -(a:f64, b:Self):Self { (Self){a - b.real, -b.imag} }
    static let -(a:Self):Self { (Self){-a.real, -a.imag} }
    static let *(a:Self, b:Self):Self {
        (Self){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real}
    }
    static let *(a:Self, b:f64):Self { (Self){a.real * b, a.imag * b} }
    static let *(a:f64, b:Self):Self { (Self){a * b.real, a * b.imag} }

    // Smith's algorithm, which does not overflow where |b|² would, in Baudin
    // and Smith's form where the ratio of b's parts is subnormal; by 0 it is
    // infinite, and by an infinity 0, as C's is
    static let /(a:Self, b:Self):Self {
        if b.real == 0.0 && b.imag == 0.0 {
            return (Self){a.real / b.real, a.imag / b.real}
        }
        if isinf(b.real) != 0 || isinf(b.imag) != 0 {
            if isfinite(a.real) == 0 || isfinite(a.imag) == 0 {
                return (Self){NAN, NAN}
            }
            let c:f64 = copysign(isinf(b.real) != 0 ? 1.0 : 0.0, b.real)
            let d:f64 = copysign(isinf(b.imag) != 0 ? 1.0 : 0.0, b.imag)
            return (Self){0.0 * (a.real * c + a.imag * d), 0.0 * (a.imag * c - a.real * d)}
        }
        if fmax(fabs(b.real), fabs(b.imag)) > 1e300 {
            return a / (b * 7.888609052210118e-31) * 7.888609052210118e-31  // 2^-100, so d cannot overflow
        }
        if fabs(b.real) >= fabs(b.imag) {
            let r:f64 = b.imag / b.real
            let d:f64 = b.real + b.imag * r
            if fabs(r) < 2.2250738585072014e-308 {  // DBL_MIN: r lost bits, or all of them
                return (Self){(a.real + a.imag * b.imag / b.real) / d, (a.imag - a.real * b.imag / b.real) / d}
            }
            return (Self){(a.real + a.imag * r) / d, (a.imag - a.real * r) / d}
        }
        let r:f64 = b.real / b.imag
        let d:f64 = b.imag + b.real * r
        if fabs(r) < 2.2250738585072014e-308 {
            return (Self){(a.real * b.real / b.imag + a.imag) / d, (a.imag * b.real / b.imag - a.real) / d}
        }
        return (Self){(a.real * r + a.imag) / d, (a.imag * r - a.real) / d}
    }
    static let /(a:Self, b:f64):Self { (Self){a.real / b, a.imag / b} }
    static let /(a:f64, b:Self):Self { Self(a) / b }

    static let ==(a:Self, b:Self):bool { a.real == b.real && a.imag == b.imag }
    static let !=(a:Self, b:Self):bool { a.real != b.real || a.imag != b.imag }
}

extend cf32 {
    // Self is cf32 (#140): each operator is a function of the type (#135)
    static let +(a:Self, b:Self):Self { (Self){a.real + b.real, a.imag + b.imag} }
    static let +(a:Self, b:f32):Self { (Self){a.real + b, a.imag} }
    static let +(a:f32, b:Self):Self { (Self){a + b.real, b.imag} }
    static let -(a:Self, b:Self):Self { (Self){a.real - b.real, a.imag - b.imag} }
    static let -(a:Self, b:f32):Self { (Self){a.real - b, a.imag} }
    static let -(a:f32, b:Self):Self { (Self){a - b.real, -b.imag} }
    static let -(a:Self):Self { (Self){-a.real, -a.imag} }
    static let *(a:Self, b:Self):Self {
        (Self){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real}
    }
    static let *(a:Self, b:f32):Self { (Self){a.real * b, a.imag * b} }
    static let *(a:f32, b:Self):Self { (Self){a * b.real, a * b.imag} }
    static let /(a:Self, b:Self):Self { Self(cf64(a) / cf64(b)) }
    static let /(a:Self, b:f32):Self { (Self){a.real / b, a.imag / b} }
    static let /(a:f32, b:Self):Self { Self(f64(a) / cf64(b)) }

    static let ==(a:Self, b:Self):bool { a.real == b.real && a.imag == b.imag }
    static let !=(a:Self, b:Self):bool { a.real != b.real || a.imag != b.imag }
}

// ---------- a Gaussian integer's arithmetic (#819) ----------

// one part of a quotient, (p + q) / d, cut toward zero as an integer's
// is, or the nearest where near is true, a half away from zero. p and q
// are products of two i64s: their sum passes an i128 where both are
// 2^126, so it is kept as a sign and a size
let ci64_part(p:i128, q:i128, d:u128, near:bool):i64 {
    var negative = false
    var size:u128 = 0
    if p >= 0 && q >= 0 {
        size = (p as u128) + (q as u128)
    } else {
        let s:i128 = p + q
        negative = s < 0
        size = negative ? (0 as u128) - (s as u128) : s as u128
    }
    var n:u128 = size / d
    let left:u128 = size % d
    if near && left >= d - left { n += 1 }
    let m:u64 = n as u64
    return (negative ? (0 as u64) - m : m) as i64
}

// a / b: a times b's conjugate, each part divided by b's norm; by 0 each
// part is an i64's division by 0, the platform's. The 0 is read through
// a volatile (#821): C, which knows b's part is 0 there, made of the
// quotient what it would, and the part was whatever the stack held
let ci64_quotient(a:ci64, b:ci64, near:bool):ci64 {
    if b.real == 0 && b.imag == 0 {
        var zero:volatile i64 = 0
        let d:i64 = zero
        return (ci64){a.real / d, a.imag / d}
    }
    let d:u128 = ((b.real as i128) * (b.real as i128)) as u128 + ((b.imag as i128) * (b.imag as i128)) as u128
    let real:i64 = ci64_part((a.real as i128) * (b.real as i128), (a.imag as i128) * (b.imag as i128), d, near)
    let imag:i64 = ci64_part((a.imag as i128) * (b.real as i128), -((a.real as i128) * (b.imag as i128)), d, near)
    return (ci64){real, imag}
}

// what a / b leaves, a - q * b: reckoned in i128s, as q * b may pass an
// i64 where what is left does not
let ci64_left(a:ci64, b:ci64, near:bool):ci64 {
    let q = ci64_quotient(a, b, near)
    let real:i128 = (a.real as i128) - ((q.real as i128) * (b.real as i128) - (q.imag as i128) * (b.imag as i128))
    let imag:i128 = (a.imag as i128) - ((q.real as i128) * (b.imag as i128) + (q.imag as i128) * (b.real as i128))
    return (ci64){real as i64, imag as i64}
}

extend ci64 {
    // + - * are exact, where each part fits an i64; an i64 on either side
    static let +(a:Self, b:Self):Self { (Self){a.real + b.real, a.imag + b.imag} }
    static let +(a:Self, b:i64):Self { (Self){a.real + b, a.imag} }
    static let +(a:i64, b:Self):Self { (Self){a + b.real, b.imag} }
    static let -(a:Self, b:Self):Self { (Self){a.real - b.real, a.imag - b.imag} }
    static let -(a:Self, b:i64):Self { (Self){a.real - b, a.imag} }
    static let -(a:i64, b:Self):Self { (Self){a - b.real, -b.imag} }
    static let -(a:Self):Self { (Self){-a.real, -a.imag} }
    static let *(a:Self, b:Self):Self {
        (Self){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real}
    }
    static let *(a:Self, b:i64):Self { (Self){a.real * b, a.imag * b} }
    static let *(a:i64, b:Self):Self { (Self){a * b.real, a * b.imag} }

    // a / b is cut toward zero in each part, as C's quotient of integers
    // is: ci64(7) / ci64(2) is 3, as 7 / 2 is. a % b is a - a / b * b,
    // which may be of a greater norm than b: gcd is by the nearest
    static let /(a:Self, b:Self):Self { ci64_quotient(a, b, false) }
    static let /(a:Self, b:i64):Self { (Self){a.real / b, a.imag / b} }
    static let /(a:i64, b:Self):Self { ci64_quotient((Self){a, 0}, b, false) }
    static let %(a:Self, b:Self):Self { ci64_left(a, b, false) }
    static let %(a:Self, b:i64):Self { (Self){a.real % b, a.imag % b} }
    static let %(a:i64, b:Self):Self { ci64_left((Self){a, 0}, b, false) }

    static let ==(a:Self, b:Self):bool { a.real == b.real && a.imag == b.imag }
    static let !=(a:Self, b:Self):bool { a.real != b.real || a.imag != b.imag }
}

// the conjugate, the norm, real² + imag², an integer, and the magnitude
// and the angle, floats
let conj(z:ci64):ci64 { (ci64){z.real, -z.imag} }
let norm(z:ci64):i64 { z.real * z.real + z.imag * z.imag }
let abs(z:ci64):f64 { hypot(f64(z.real), f64(z.imag)) }
let arg(z:ci64):f64 { atan2(f64(z.imag), f64(z.real)) }

// the greatest common divisor, Euclid's: each step leaves a - q * b of
// the nearest q, whose norm is half of b's at most. Of the four that
// differ by a unit, 1, i, -1 and -i, it is the one right of the
// imaginary axis and not below the real one, real > 0 and imag >= 0;
// gcd(0, 0) is 0
let gcd(a:ci64, b:ci64):ci64 {
    var x = a
    var y = b
    while y.real != 0 || y.imag != 0 {
        let r = ci64_left(x, y, true)
        x = y
        y = r
    }
    if x.real > 0 && x.imag >= 0 { return x }
    if x.real <= 0 && x.imag > 0 { return (ci64){x.imag, -x.real} }
    if x.real < 0 && x.imag <= 0 { return (ci64){-x.real, -x.imag} }
    return (ci64){-x.imag, x.real}
}

// z to the n, by squaring; n is 0 or more, as an integer's exponent is
let pow(z:ci64, n:i64):ci64 {
    if n < 0 { kv_array_fail("'**' of a ci64 takes an exponent of 0 or more: a power of an integer less than 0 is no integer") }
    var r = (ci64){1, 0}
    var b = z
    var e:i64 = n
    while e > 0 {
        if (e & 1) != 0 { r = r * b }
        e >>= 1
        if e > 0 { b = b * b }
    }
    return r
}

// ---------- parts ----------

let conj(z:cf64):cf64 { (cf64){z.real, -z.imag} }
let conj(z:cf32):cf32 { (cf32){z.real, -z.imag} }

// the magnitude |z|, without overflow where z.real² would
let abs(z:cf64):f64 { hypot(z.real, z.imag) }
let abs(z:cf32):f32 { f32(abs(cf64(z))) }

// the angle from the positive real axis, from -π (just below the negative
// real axis, where imag is -0) to π
let arg(z:cf64):f64 { atan2(z.imag, z.real) }
let arg(z:cf32):f32 { f32(arg(cf64(z))) }

// |z|²
let norm(z:cf64):f64 { z.real * z.real + z.imag * z.imag }
let norm(z:cf32):f32 { z.real * z.real + z.imag * z.imag }

// ---------- exponentials and logarithms ----------

// exp(z) = exp(z.real) (cos z.imag + i sin z.imag)
let exp(z:cf64):cf64 {
    if z.imag == 0.0 {
        return (cf64){exp(z.real), z.imag}  // not ∞ × 0 for a large real one
    }
    if z.real > 709.0 {
        // exp(z.real) overflows where a part need not: its half, twice
        let h:f64 = exp(z.real / 2.0)
        return (cf64){h * cos(z.imag) * h, h * sin(z.imag) * h}
    }
    return exp(z.real) * (cf64){cos(z.imag), sin(z.imag)}
}

// the principal value, log|z| + i arg z, with log1p where a part is near
// ±1, and |z| scaled where it would overflow or lose bits
let log(z:cf64):cf64 {
    let a:f64 = fmax(fabs(z.real), fabs(z.imag))
    let b:f64 = fmin(fabs(z.real), fabs(z.imag))
    if a > 0.5 && a < 2.0 {
        return (cf64){0.5 * log1p((a - 1.0) * (a + 1.0) + b * b), arg(z)}
    }
    if a > 1e300 {
        return (cf64){log(abs(z * 0.25)) + 1.3862943611198906, arg(z)}  // + log 4
    }
    if a > 0.0 && a < 1e-300 {
        return (cf64){log(abs(z * 2.028240960365167e31)) - 72.0873067782343, arg(z)}  // 2^104
    }
    return (cf64){log(abs(z)), arg(z)}
}

// the principal square root, whose real part is never negative
let sqrt(z:cf64):cf64 {
    if z.real == 0.0 && z.imag == 0.0 {
        return (cf64){0.0, z.imag}
    }
    // an infinite part, as C99 gives it, also beside a NaN
    if isinf(z.imag) != 0 {
        return (cf64){INFINITY, z.imag}
    }
    if isinf(z.real) != 0 {
        if z.real > 0.0 {
            return (cf64){z.real, isnan(z.imag) != 0 ? z.imag : copysign(0.0, z.imag)}
        }
        return (cf64){isnan(z.imag) != 0 ? z.imag : 0.0, copysign(INFINITY, z.imag)}
    }
    // t = √((|z.real| + |z|) / 2), its sum scaled by an even power of 2
    // where it would overflow or lose bits; the other part from z itself
    let big:f64 = fmax(fabs(z.real), fabs(z.imag))
    var t:f64 = 0.0
    if big > 1e300 {
        let s:cf64 = z * 7.888609052210118e-31  // 2^-100
        t = sqrt((fabs(s.real) + abs(s)) / 2.0) * 1125899906842624.0  // 2^50
    } else if big < 1e-300 {
        let s:cf64 = z * 2.028240960365167e31  // 2^104
        t = sqrt((fabs(s.real) + abs(s)) / 2.0) * 2.220446049250313e-16  // 2^-52
    } else {
        t = sqrt((fabs(z.real) + abs(z)) / 2.0)
    }
    if z.real >= 0.0 {
        return (cf64){t, z.imag / (2.0 * t)}
    }
    return (cf64){fabs(z.imag) / (2.0 * t), copysign(t, z.imag)}
}

// z to the power w: exp(w log z); 0 to a power whose real part is
// positive is 0, and to a negative real power infinite, as 1 / 0 is
let pow(z:cf64, w:cf64):cf64 {
    if z.real == 0.0 && z.imag == 0.0 {
        if w.real == 0.0 && w.imag == 0.0 {
            return cf64(1.0)
        }
        if w.real > 0.0 {
            return cf64(0.0)
        }
        if w.real < 0.0 && w.imag == 0.0 {
            return cf64(1.0) / z
        }
    }
    return exp(w * log(z))
}
let pow(z:cf64, x:f64):cf64 { pow(z, cf64(x)) }
let pow(x:f64, w:cf64):cf64 { pow(cf64(x), w) }

let exp(z:cf32):cf32 { cf32(exp(cf64(z))) }
let log(z:cf32):cf32 { cf32(log(cf64(z))) }
let sqrt(z:cf32):cf32 { cf32(sqrt(cf64(z))) }
let pow(z:cf32, w:cf32):cf32 { cf32(pow(cf64(z), cf64(w))) }
let pow(z:cf32, x:f32):cf32 { cf32(pow(cf64(z), f64(x))) }
let pow(x:f32, w:cf32):cf32 { cf32(pow(f64(x), cf64(w))) }

// ---------- hyperbolic and trigonometric functions ----------
//
// The inverses take their principal values, with C's branch cuts and signs
// of zero on them. The trigonometric functions are the hyperbolic ones at
// iz, as C99 defines them: sin z = -i sinh(iz), cos z = cosh(iz),
// tan z = -i tanh(iz), asin z = -i asinh(iz), atan z = -i atanh(iz).

// sinh(a + ib) = sinh a cos b + i cosh a sin b; where e^|a| overflows,
// sinh a and cosh a are ±e^|a| / 2, which is split in two halves
let sinh(z:cf64):cf64 {
    if z.imag == 0.0 {
        return (cf64){sinh(z.real), z.imag}
    }
    if fabs(z.real) > 709.0 {
        let h:f64 = exp(fabs(z.real) / 2.0)
        return (cf64){copysign(1.0, z.real) * (h * cos(z.imag) * 0.5) * h, h * sin(z.imag) * 0.5 * h}
    }
    return (cf64){sinh(z.real) * cos(z.imag), cosh(z.real) * sin(z.imag)}
}

// cosh(a + ib) = cosh a cos b + i sinh a sin b
let cosh(z:cf64):cf64 {
    if z.imag == 0.0 {
        return (cf64){cosh(z.real), copysign(1.0, z.real) * z.imag}
    }
    if fabs(z.real) > 709.0 {
        let h:f64 = exp(fabs(z.real) / 2.0)
        return (cf64){h * cos(z.imag) * 0.5 * h, copysign(1.0, z.real) * (h * sin(z.imag) * 0.5) * h}
    }
    return (cf64){cosh(z.real) * cos(z.imag), sinh(z.real) * sin(z.imag)}
}

// by Kahan's algorithm, which neither overflows for a large a nor loses
// accuracy near the poles
let tanh(z:cf64):cf64 {
    if fabs(z.real) > 22.0 {
        // tanh a is ±1 to the last bit, and the rest falls as e^-2|a|
        let e:f64 = exp(-fabs(z.real))
        return (cf64){copysign(1.0, z.real), 4.0 * sin(z.imag) * cos(z.imag) * e * e}
    }
    let t:f64 = tan(z.imag)
    let beta:f64 = 1.0 + t * t  // 1 / cos² b
    let s:f64 = sinh(z.real)
    let rho:f64 = sqrt(1.0 + s * s)  // cosh a
    let d:f64 = 1.0 + beta * s * s
    return (cf64){beta * rho * s / d, t / d}
}

let sin(z:cf64):cf64 {
    let w:cf64 = sinh((cf64){-z.imag, z.real})
    return (cf64){w.imag, -w.real}
}

let cos(z:cf64):cf64 { cosh((cf64){-z.imag, z.real}) }

let tan(z:cf64):cf64 {
    let w:cf64 = tanh((cf64){-z.imag, z.real})
    return (cf64){w.imag, -w.real}
}

let asinh(z:cf64):cf64

// asin and acos by Kahan's formulas, which neither cancel near 0 and ±1
// nor overflow for a large |z|; beyond 1e300 by asinh's, as -i asinh(iz),
// and for acos its angle and -asin z's imaginary part
let asin(z:cf64):cf64 {
    if fmax(fabs(z.real), fabs(z.imag)) > 1e300 {
        let w:cf64 = asinh((cf64){-z.imag, z.real})
        return (cf64){w.imag, -w.real}
    }
    let s:cf64 = sqrt(1.0 - z)
    let t:cf64 = sqrt(1.0 + z)
    return (cf64){atan2(z.real, (s * t).real), asinh((conj(s) * t).imag)}
}

let acos(z:cf64):cf64 {
    if fmax(fabs(z.real), fabs(z.imag)) > 1e300 {
        // the angle itself, as π/2 - asin z would lose it near the real axis
        let w:cf64 = asin(z)
        return (cf64){atan2(fabs(z.imag), z.real), -w.imag}
    }
    let s:cf64 = sqrt(1.0 - z)
    let t:cf64 = sqrt(1.0 + z)
    return (cf64){2.0 * atan2(s.real, t.real), asinh((conj(t) * s).imag)}
}

// asinh z = -i asin(iz), as asin z = -i asinh(iz) and asin is odd;
// beyond 1e300 it is log 2z, for z.real ≥ 0, and odd
let asinh(z:cf64):cf64 {
    if fmax(fabs(z.real), fabs(z.imag)) > 1e300 {
        if signbit(z.real) != 0 {
            return -asinh(-z)
        }
        let w:cf64 = log(z)
        return (cf64){w.real + 0.6931471805599453, w.imag}
    }
    let w:cf64 = asin((cf64){-z.imag, z.real})
    return (cf64){w.imag, -w.real}
}

// Kahan's formula, as for acos; beyond 1e300, log 2z
let acosh(z:cf64):cf64 {
    if fmax(fabs(z.real), fabs(z.imag)) > 1e300 {
        let w:cf64 = log(z)
        return (cf64){w.real + 0.6931471805599453, w.imag}
    }
    let s:cf64 = sqrt(z - 1.0)
    let t:cf64 = sqrt(z + 1.0)
    return (cf64){asinh((conj(s) * t).real), 2.0 * atan2(s.imag, t.real)}
}

// atanh z = (log(1 + z) - log(1 - z)) / 2, written so that it neither
// cancels near 0 and -1 nor overflows for a large |z|
let atanh(z:cf64):cf64 {
    if signbit(z.real) != 0 {
        return -atanh(-z)  // atanh is odd
    }
    let x:f64 = z.real
    let y:f64 = z.imag
    if x > 1e150 || fabs(y) > 1e150 {
        // 1/z + iπ/2, its sign that of y
        let h:f64 = abs(z)
        return (cf64){x / h / h, copysign(1.5707963267948966, y)}
    }
    if x == 1.0 && y != 0.0 && fabs(y) < 1e-150 {
        // y² would underflow: log(2 / |y|) / 2 + iπ/4, its sign that of y
        return (cf64){0.5 * (0.6931471805599453 - log(fabs(y))), copysign(0.7853981633974483, y)}
    }
    let d:f64 = (1.0 - x) * (1.0 - x) + y * y
    return (cf64){0.25 * log1p(4.0 * x / d), 0.5 * atan2(2.0 * y, (1.0 - x) * (1.0 + x) - y * y)}
}

// atan z = -i atanh(iz)
let atan(z:cf64):cf64 {
    let w:cf64 = atanh((cf64){-z.imag, z.real})
    return (cf64){w.imag, -w.real}
}

let sinh(z:cf32):cf32 { cf32(sinh(cf64(z))) }
let cosh(z:cf32):cf32 { cf32(cosh(cf64(z))) }
let tanh(z:cf32):cf32 { cf32(tanh(cf64(z))) }
let sin(z:cf32):cf32 { cf32(sin(cf64(z))) }
let cos(z:cf32):cf32 { cf32(cos(cf64(z))) }
let tan(z:cf32):cf32 { cf32(tan(cf64(z))) }
let asin(z:cf32):cf32 { cf32(asin(cf64(z))) }
let acos(z:cf32):cf32 { cf32(acos(cf64(z))) }
let asinh(z:cf32):cf32 { cf32(asinh(cf64(z))) }
let acosh(z:cf32):cf32 { cf32(acosh(cf64(z))) }
let atanh(z:cf32):cf32 { cf32(atanh(cf64(z))) }
let atan(z:cf32):cf32 { cf32(atan(cf64(z))) }

// ---------- methods and constants (#148) ----------

extend f64 {
    // the constants of math.h, as attributes of the type (#148): f64.tau, f64.e;
    // f64.pi, f64.infinity and f64.nan are the language's, with no import (#546)
    static let tau:Self = 6.283185307179586
    static let e:Self = 2.718281828459045
    static let ln2:Self = 0.6931471805599453
    static let ln10:Self = 2.302585092994046
    static let log2e:Self = 1.4426950408889634
    static let log10e:Self = 0.4342944819032518
    static let sqrt2:Self = 1.4142135623730951
    static let epsilon:Self = DBL_EPSILON
    static let max:Self = DBL_MAX
    static let min:Self = DBL_MIN

    // each function of math.h as a method, x.sin(): the function by another name
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let sqrt():Self { sqrt(self) }
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let exp2():Self { exp2(self) }
    let expm1():Self { expm1(self) }
    let log2():Self { log2(self) }
    let log10():Self { log10(self) }
    let log1p():Self { log1p(self) }
    let cbrt():Self { cbrt(self) }
    let floor():Self { floor(self) }
    let ceil():Self { ceil(self) }
    let round():Self { round(self) }
    let trunc():Self { trunc(self) }
    let erf():Self { erf(self) }
    let erfc():Self { erfc(self) }
    let tgamma():Self { tgamma(self) }
    let lgamma():Self { lgamma(self) }
    let abs():Self { fabs(self) }
    let pow(y:Self):Self { pow(self, y) }
    let hypot(y:Self):Self { hypot(self, y) }
    let fmod(y:Self):Self { fmod(self, y) }
    let fmin(y:Self):Self { fmin(self, y) }
    let fmax(y:Self):Self { fmax(self, y) }
    let copysign(y:Self):Self { copysign(self, y) }
    let atan2(x:Self):Self { atan2(self, x) }
    let fma(y:Self, z:Self):Self { fma(self, y, z) }

    let isnan:bool { self != self }
    let isinf:bool { self == Self.infinity || self == -Self.infinity }
    let isfinite:bool { !.isnan && !.isinf }
    let i:cf64 { cf64(0.0, self) }                 // x rotated a quarter turn: cf64(0, x)
}

extend f32 {
    // the constants of math.h, as attributes of the type (#148): f32.tau, f32.e;
    // f32.pi, f32.infinity and f32.nan are the language's (#546)
    static let tau:Self = 6.283185307179586:Self
    static let e:Self = 2.718281828459045:Self
    static let ln2:Self = 0.6931471805599453:Self
    static let ln10:Self = 2.302585092994046:Self
    static let log2e:Self = 1.4426950408889634:Self
    static let log10e:Self = 0.4342944819032518:Self
    static let sqrt2:Self = 1.4142135623730951:Self
    static let epsilon:Self = FLT_EPSILON
    static let max:Self = FLT_MAX
    static let min:Self = FLT_MIN

    // each function of math.h as a method, x.sin(): the function by another name
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let sqrt():Self { sqrt(self) }
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let exp2():Self { exp2(self) }
    let expm1():Self { expm1(self) }
    let log2():Self { log2(self) }
    let log10():Self { log10(self) }
    let log1p():Self { log1p(self) }
    let cbrt():Self { cbrt(self) }
    let floor():Self { floor(self) }
    let ceil():Self { ceil(self) }
    let round():Self { round(self) }
    let trunc():Self { trunc(self) }
    let erf():Self { erf(self) }
    let erfc():Self { erfc(self) }
    let tgamma():Self { tgamma(self) }
    let lgamma():Self { lgamma(self) }
    let abs():Self { fabs(self) }
    let pow(y:Self):Self { pow(self, y) }
    let hypot(y:Self):Self { hypot(self, y) }
    let fmod(y:Self):Self { fmod(self, y) }
    let fmin(y:Self):Self { fmin(self, y) }
    let fmax(y:Self):Self { fmax(self, y) }
    let copysign(y:Self):Self { copysign(self, y) }
    let atan2(x:Self):Self { atan2(self, x) }
    let fma(y:Self, z:Self):Self { fma(self, y, z) }

    let isnan:bool { self != self }
    let isinf:bool { self == Self.infinity || self == -Self.infinity }
    let isfinite:bool { !.isnan && !.isinf }
    let i:cf32 { cf32(0.0:Self, self) }                 // x rotated a quarter turn: cf32(0, x)
}

extend cf64 {
    // the functions as methods, z.exp(), and z.i, z rotated a quarter turn:
    // z times i, (-imag, real), 0 - imag so that no zero turns negative
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let sqrt():Self { sqrt(self) }
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let conj():Self { conj(self) }
    let abs():f64 { abs(self) }
    let arg():f64 { arg(self) }
    let norm():f64 { norm(self) }
    let pow(w:Self):Self { pow(self, w) }
    let i:Self { Self(0.0 - .imag, .real) }

    // its text as its parts' (#558): (+0x1.8p0-0x1p+1.i), and (+1.5-2.0.i)
    let hex:String { complex_text(self.real.hex, self.imag.hex) }
    let dec:String { complex_text(self.real.dec, self.imag.dec) }

    // its text (#570), which print shows and .cstr gives: (1.5-2.0.i),
    // each part as print writes an f64, the imaginary part's sign joining
    // the two; both parts always, a zero with its sign, (-0.0+0.0.i)
    let string:String { complex_text(`${self.real}`, `${self.imag}`) }

    // z ** w (#380), pow's: a cf64 or an f64 on either side
    static let **(a:Self, b:Self):Self { pow(a, b) }
    static let **(a:Self, b:f64):Self { pow(a, b) }
    static let **(a:f64, b:Self):Self { pow(a, b) }
}

extend cf32 {
    // the functions as methods, z.exp(), and z.i, z rotated a quarter turn
    let exp():Self { exp(self) }
    let log():Self { log(self) }
    let sqrt():Self { sqrt(self) }
    let sin():Self { sin(self) }
    let cos():Self { cos(self) }
    let tan():Self { tan(self) }
    let sinh():Self { sinh(self) }
    let cosh():Self { cosh(self) }
    let tanh():Self { tanh(self) }
    let asin():Self { asin(self) }
    let acos():Self { acos(self) }
    let atan():Self { atan(self) }
    let asinh():Self { asinh(self) }
    let acosh():Self { acosh(self) }
    let atanh():Self { atanh(self) }
    let conj():Self { conj(self) }
    let abs():f32 { abs(self) }
    let arg():f32 { arg(self) }
    let norm():f32 { norm(self) }
    let pow(w:Self):Self { pow(self, w) }
    let i:Self { Self(0.0:f32 - .imag, .real) }

    // its text as its parts' (#558), as cf64's
    let hex:String { complex_text(self.real.hex, self.imag.hex) }
    let dec:String { complex_text(self.real.dec, self.imag.dec) }

    // its text (#570), as cf64's, of its f32 parts: (0.1-2.0.i)
    let string:String { complex_text(`${self.real}`, `${self.imag}`) }

    // z ** w (#380), pow's: a cf32 or an f32 on either side
    static let **(a:Self, b:Self):Self { pow(a, b) }
    static let **(a:Self, b:f32):Self { pow(a, b) }
    static let **(a:f32, b:Self):Self { pow(a, b) }
}

// a Gaussian integer's methods (#819), z.conj(), and z.i, z rotated a
// quarter turn; n.i of an i64 is ci64(0, n)
extend ci64 {
    let conj():Self { conj(self) }
    let norm():i64 { norm(self) }
    let abs():f64 { abs(self) }
    let arg():f64 { arg(self) }
    let gcd(b:Self):Self { gcd(self, b) }
    let pow(n:i64):Self { pow(self, n) }
    let i:Self { (Self){-.imag, .real} }

    // its text as its parts' (#558): (+0x3-0x4.i), and (+3-4.i)
    let hex:String { complex_text(self.real.hex, self.imag.hex) }
    let dec:String { complex_text(self.real.dec, self.imag.dec) }

    // its text, which print shows and .cstr gives: (3-4.i), both parts
    // always
    let string:String { complex_text(`${self.real}`, `${self.imag}`) }

    // z ** n, pow's
    static let **(a:Self, b:i64):Self { pow(a, b) }
}

extend i64 {
    let i:ci64 { (ci64){0, self} }                    // n rotated a quarter turn: ci64(0, n)
}

// ---------- a Gaussian integer of two i128s (#830) ----------

// ci128 is ci64's kin of two i128s, complexInt128 by its long name: the
// same makers, operators, gcd, ** and text, an i128 on either side, and
// n.i of an i128. Its quotient is reckoned in 256 bits, which are this
// file's own, two u128s: the prelude's math leans on no BigInt.
struct ci128 {
    real: i128
    imag: i128
}
typealias complexInt128 = ci128

let ci128(real:i128, imag:i128):ci128 { (ci128){real, imag} }
let ci128(real:i128):ci128 { (ci128){real, 0} }
let ci128(z:ci64):ci128 { (ci128){z.real, z.imag} }
let ci128(z:cf64):ci128 { (ci128){i128(z.real), i128(z.imag)} }
let ci128(z:cf32):ci128 { (ci128){i128(z.real), i128(z.imag)} }
let ci64(z:ci128):ci64 { (ci64){i64(z.real), i64(z.imag)} }   // each part the nearest i64
let cf64(z:ci128):cf64 { (cf64){f64(z.real), f64(z.imag)} }
let cf32(z:ci128):cf32 { (cf32){f32(z.real), f32(z.imag)} }

// an imaginary part after a -, as complex_minus64: i128.min's too
let complex_minus128(imag:cstr, base:i64):i128 {
    let m:u128 = u128(imag, base)
    if m > ((1 as u128) << 127) { return i128.min }
    return ((0 as u128) - m) as i128
}

// a ci128 of its text, as a ci64's: each part read as i128(text, base)
// reads it, and text that is no Gaussian integer 0
let ci128(text:cstr, base:i64):ci128 {
    var z = (ci128){0, 0}
    if base < 2 || base > 36 { return z }
    let at = complex_layout(text, base)
    if at.end < 0 { return z }
    if at.real >= 0 {
        let real:cstr := &text[at.real]
        z.real = i128(real, base)
    }
    if at.imag >= 0 {
        let imag:cstr := &text[at.imag]
        z.imag = at.negative ? complex_minus128(imag, base) : i128(imag, base)
    }
    return z
}
let ci128(text:cstr):ci128 { ci128(text, 10) }
let ci128(text:const String^, base:i64):ci128 { ci128(text^.cstr, base) }
let ci128(text:const String^):ci128 { ci128(text^.cstr, 10) }

// 256 bits with no sign, hi * 2^128 + lo
struct ci128_wide {
    lo: u128
    hi: u128
}

// a * b whole, of two u128s, by their halves of 64 bits
let ci128_product(a:u128, b:u128):ci128_wide {
    let m:u128 = ((1 as u128) << 64) - 1
    let p00:u128 = (a & m) * (b & m)
    let p01:u128 = (a & m) * (b >> 64)
    let p10:u128 = (a >> 64) * (b & m)
    let p11:u128 = (a >> 64) * (b >> 64)
    let mid:u128 = (p00 >> 64) + (p01 & m) + (p10 & m)
    return (ci128_wide){(p00 & m) | ((mid & m) << 64), p11 + (p01 >> 64) + (p10 >> 64) + (mid >> 64)}
}
let ci128_sum(x:ci128_wide, y:ci128_wide):ci128_wide {
    let lo:u128 = x.lo + y.lo
    var carry:u128 = 0
    if lo < x.lo { carry = 1 }
    return (ci128_wide){lo, x.hi + y.hi + carry}
}
// x less y, y no greater than x
let ci128_less(x:ci128_wide, y:ci128_wide):ci128_wide {
    var borrow:u128 = 0
    if x.lo < y.lo { borrow = 1 }
    return (ci128_wide){x.lo - y.lo, x.hi - y.hi - borrow}
}
let ci128_below(x:ci128_wide, y:ci128_wide):bool { x.hi < y.hi || (x.hi == y.hi && x.lo < y.lo) }
let ci128_size(v:i128):u128 { v < 0 ? (0 as u128) - (v as u128) : v as u128 }

// one part of a quotient: p1 * p2 and q1 * q2, added, or the second
// taken from the first where minus is true, and divided by d, which is
// not 0: cut toward zero, or the nearest where near is true, a half away
// from zero. The two products and their sum are whole, a sign and 256
// bits; the quotient is taken a bit at a time
let ci128_part(p1:i128, p2:i128, q1:i128, q2:i128, minus:bool, d:ci128_wide, near:bool):i128 {
    let p = ci128_product(ci128_size(p1), ci128_size(p2))
    let q = ci128_product(ci128_size(q1), ci128_size(q2))
    let pn:bool = (p1 < 0) != (p2 < 0)
    let qn:bool = ((q1 < 0) != (q2 < 0)) != minus
    var negative = pn
    var size = (ci128_wide){0, 0}
    if pn == qn {
        size = ci128_sum(p, q)
    } else if ci128_below(p, q) {
        size = ci128_less(q, p)
        negative = qn
    } else {
        size = ci128_less(p, q)
    }
    var r = (ci128_wide){0, 0}
    var n:u128 = 0
    var i:i64 = size.hi == 0 ? 127 : 255
    while i >= 0 {
        let bit:u128 = i >= 128 ? (size.hi >> (i - 128)) & 1 : (size.lo >> i) & 1
        r = (ci128_wide){(r.lo << 1) | bit, (r.hi << 1) | (r.lo >> 127)}
        n = n << 1
        if !ci128_below(r, d) {
            r = ci128_less(r, d)
            n |= 1
        }
        i -= 1
    }
    if near && !ci128_below(r, ci128_less(d, r)) { n += 1 }
    return (negative ? (0 as u128) - n : n) as i128
}

// whether v is within 2^62 of 0: four such parts make a quotient that a
// ci64's reckoning gives whole
let ci128_small(v:i128):bool { v > -4611686018427387904 && v < 4611686018427387904 }

// a / b: a times b's conjugate, each part divided by b's norm; by 0 each
// part is an i128's division by 0, the platform's, the 0 read through a
// volatile as a ci64's is (#821)
let ci128_quotient(a:ci128, b:ci128, near:bool):ci128 {
    if b.real == 0 && b.imag == 0 {
        var zero:volatile i128 = 0
        let d:i128 = zero
        return (ci128){a.real / d, a.imag / d}
    }
    if ci128_small(a.real) && ci128_small(a.imag) && ci128_small(b.real) && ci128_small(b.imag) {
        return ci128(ci64_quotient((ci64){a.real as i64, a.imag as i64}, (ci64){b.real as i64, b.imag as i64}, near))
    }
    let d = ci128_sum(ci128_product(ci128_size(b.real), ci128_size(b.real)), ci128_product(ci128_size(b.imag), ci128_size(b.imag)))
    let real:i128 = ci128_part(a.real, b.real, a.imag, b.imag, false, d, near)
    let imag:i128 = ci128_part(a.imag, b.real, a.real, b.imag, true, d, near)
    return (ci128){real, imag}
}

// what a / b leaves, a - q * b: reckoned in u128s, which wrap, as q * b
// may pass an i128 where what is left does not
let ci128_left(a:ci128, b:ci128, near:bool):ci128 {
    let q = ci128_quotient(a, b, near)
    let real:u128 = (a.real as u128) - ((q.real as u128) * (b.real as u128) - (q.imag as u128) * (b.imag as u128))
    let imag:u128 = (a.imag as u128) - ((q.real as u128) * (b.imag as u128) + (q.imag as u128) * (b.real as u128))
    return (ci128){real as i128, imag as i128}
}

extend ci128 {
    // + - * are exact, where each part fits an i128; an i128 on either side
    static let +(a:Self, b:Self):Self { (Self){a.real + b.real, a.imag + b.imag} }
    static let +(a:Self, b:i128):Self { (Self){a.real + b, a.imag} }
    static let +(a:i128, b:Self):Self { (Self){a + b.real, b.imag} }
    static let -(a:Self, b:Self):Self { (Self){a.real - b.real, a.imag - b.imag} }
    static let -(a:Self, b:i128):Self { (Self){a.real - b, a.imag} }
    static let -(a:i128, b:Self):Self { (Self){a - b.real, -b.imag} }
    static let -(a:Self):Self { (Self){-a.real, -a.imag} }
    static let *(a:Self, b:Self):Self {
        (Self){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real}
    }
    static let *(a:Self, b:i128):Self { (Self){a.real * b, a.imag * b} }
    static let *(a:i128, b:Self):Self { (Self){a * b.real, a * b.imag} }

    // a / b is cut toward zero in each part, and a % b is a - a / b * b,
    // as a ci64's
    static let /(a:Self, b:Self):Self { ci128_quotient(a, b, false) }
    static let /(a:Self, b:i128):Self { (Self){a.real / b, a.imag / b} }
    static let /(a:i128, b:Self):Self { ci128_quotient((Self){a, 0}, b, false) }
    static let %(a:Self, b:Self):Self { ci128_left(a, b, false) }
    static let %(a:Self, b:i128):Self { (Self){a.real % b, a.imag % b} }
    static let %(a:i128, b:Self):Self { ci128_left((Self){a, 0}, b, false) }

    static let ==(a:Self, b:Self):bool { a.real == b.real && a.imag == b.imag }
    static let !=(a:Self, b:Self):bool { a.real != b.real || a.imag != b.imag }
}

let conj(z:ci128):ci128 { (ci128){z.real, -z.imag} }
let norm(z:ci128):i128 { z.real * z.real + z.imag * z.imag }
let abs(z:ci128):f64 { hypot(f64(z.real), f64(z.imag)) }
let arg(z:ci128):f64 { atan2(f64(z.imag), f64(z.real)) }

// the greatest common divisor, Euclid's by the nearest quotient, the one
// of real > 0 and imag >= 0, as a ci64's
let gcd(a:ci128, b:ci128):ci128 {
    var x = a
    var y = b
    while y.real != 0 || y.imag != 0 {
        let r = ci128_left(x, y, true)
        x = y
        y = r
    }
    if x.real > 0 && x.imag >= 0 { return x }
    if x.real <= 0 && x.imag > 0 { return (ci128){x.imag, -x.real} }
    if x.real < 0 && x.imag <= 0 { return (ci128){-x.real, -x.imag} }
    return (ci128){-x.imag, x.real}
}

// z to the n, by squaring; n is 0 or more
let pow(z:ci128, n:i64):ci128 {
    if n < 0 { kv_array_fail("'**' of a ci128 takes an exponent of 0 or more: a power of an integer less than 0 is no integer") }
    var r = (ci128){1, 0}
    var b = z
    var e:i64 = n
    while e > 0 {
        if (e & 1) != 0 { r = r * b }
        e >>= 1
        if e > 0 { b = b * b }
    }
    return r
}

extend ci128 {
    let conj():Self { conj(self) }
    let norm():i128 { norm(self) }
    let abs():f64 { abs(self) }
    let arg():f64 { arg(self) }
    let gcd(b:Self):Self { gcd(self, b) }
    let pow(n:i64):Self { pow(self, n) }
    let i:Self { (Self){-.imag, .real} }
    let hex:String { complex_text(self.real.hex, self.imag.hex) }
    let dec:String { complex_text(self.real.dec, self.imag.dec) }
    let string:String { complex_text(`${self.real}`, `${self.imag}`) }
    static let **(a:Self, b:i64):Self { pow(a, b) }
}

extend i128 {
    let i:ci128 { (ci128){0, self} }                  // n rotated a quarter turn: ci128(0, n)
}

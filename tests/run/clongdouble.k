// clongdouble is C's long double (#810): of the platform's size, for
// C's interfaces; C's arithmetic, converted to and from Kelvin's numbers,
// printed and read as text
#import <stdlib.h> as C
#import <math.h> as C

struct box { a:clongdouble, b:f64 }
let half(x:clongdouble):clongdouble { x / 2 }
let twice(x:clongdouble):clongdouble { x * 2 }
let twice(x:i64):i64 { x * 2 }
let G:clongdouble = 1.5
var H:clongdouble

let main():i32 {
    // C's functions of long double
    let x:clongdouble = strtold("2.5", nowhere)
    println(x, " ", sqrtl(x * 10), " ", fabsl(-x))
    // from a literal, a number, text; to a number
    var a:clongdouble = 1.5
    var d:f64 = 0.25
    var b:clongdouble = d
    var n:i64 = 3
    println(a, " ", b, " ", clongdouble(n), " ", n as clongdouble, " ", clongdouble("0x1p4"), " ", 1.5:clongdouble)
    println(f64(a), " ", f32(a), " ", i64(a), " ", u8(clongdouble(1000)), " ", a.f64, " ", 3.clongdouble)
    var e:f64 = a
    var i:i64 = a
    println(e, " ", i)
    // C's arithmetic: with an f64, an f32 or an integer it is a clongdouble
    var s:clongdouble = a + d
    var f:f32 = 0.5
    println(s, " ", a * n + 1, " ", a - f, " ", -a, " ", a / 4, " ", a ** 2, " ", 2 ** a > 2.8)
    a += 1
    a *= 2
    a -= 0.5
    a /= 2
    println(a, " ", a < 3, " ", a == 2.25, " ", a != d, " ", a > 2 ? a : d)
    // what infers it, and its type's name
    var c = a
    var w:c.type = 2
    println(c + w)
    // text
    var t:String = String(a)
    println(t, " ", `${a} ${a + 1}`, " ", a.cstr)
    // in a struct, an array, an Array, a Dictionary, an Optional, behind a pointer
    var bx:box = {1.5, 2.5}
    bx.a *= 2
    println(bx, " ", bx.a + bx.b)
    var xs:[clongdouble](2) = [1.5, 2.5]
    var sum:clongdouble = 0
    for v in xs { sum += v }
    println(xs, " ", sum)
    var ys = Array<clongdouble>([2.5, 1.5])
    ys += 0.5
    ys.sort()
    println(ys, " ", ys.map({ $0 * 2 }))
    var dd = Dictionary<String, clongdouble>()
    dd["a"] = 1.5
    println(dd)
    var o:clongdouble? = a
    if let v = o { println(v + 1) }
    var p:clongdouble^ := &a
    p^ += 1
    println(a, " ", p^)
    // functions, overloads, globals, zero where no value is given
    var z:clongdouble
    println(half(3), " ", twice(1.5), " ", twice(3), " ", G + 1, " ", H, " ", z)
    return 0
}
// out: 2.5 5.0 2.5
// out: 1.5 0.25 3.0 3.0 16.0 1.5
// out: 1.5 1.5 1 255 1.5 3.0
// out: 1.5 1
// out: 1.75 5.5 1.0 -1.5 0.375 2.25 true
// out: 2.25 true true true 2.25
// out: 4.25
// out: 2.25 2.25 3.25 2.25
// out: {a: 3.0, b: 2.5} 5.5
// out: [1.5, 2.5] 4.0
// out: [0.5, 1.5, 2.5] [1.0, 3.0, 5.0]
// out: {"a": 1.5}
// out: 3.25
// out: 3.25 3.25
// out: 1.5 3.0 6 2.5 0.0 0.0

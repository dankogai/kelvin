// A number literal where an f128 goes is read as one (#813), exact to 113
// bits: 0.1 is the nearest f128 to a tenth, where an f64 first would be
// the f64's. A declaration, an assignment, an argument, a result, a
// member, an element, an operand beside an f128, and f128(0.1) itself
struct box { a:f128, n:i64 }
let half(x:f128):f128 { x / 2 }
let twice(x:f128):f128 { x * 2 }
let twice(x:f128, y:f128):f128 { x + y }
let tenth():f128 { 0.1 }
let third():f128 { return f128(1) / 3 }
let G:f128 = 0.1
var H:f128 = -2.5

let main():i32 {
    // a declaration, and every form of a literal
    var x:f128 = 0.1
    let y:float128 = -0.1
    var z:f128 = 3
    println(x, " ", y, " ", z, " ", x.hi.hex, " ", x.lo.hex)
    var a:f128 = 1e40
    var b:f128 = 0x1.8p1
    var c:f128 = 1_000.000_1
    var d:f128 = 017
    var e:f128 = 0b101
    var f:f128 = 0xff
    println(a, " ", b, " ", c, " ", d, " ", e, " ", f)
    var i:f128 = inf
    var j:f128 = -inf
    var k:f128 = nan
    println(i, " ", j, " ", k, " ", G, " ", H)
    // past an f64's range, which an f64 first would lose
    var big:f128 = 1.18973149535723176508575932662800702e4932
    var over:f128 = 1e5000
    var tiny:f128 = 6.5e-4966
    var under:f128 = 1e-5000
    println(big, " ", over, " ", tiny, " ", under)
    // an assignment, to a variable, a member, an element and through a pointer
    x = 0.3
    var bx:box = {0.1, 2}
    bx.a = 0.7
    var xs:[f128](2) = [0.1, 0.2]
    xs[0] = 0.3
    var p:f128^ := &z
    p^ = 0.5
    println(x, " ", bx, " ", xs, " ", z)
    // an argument and a result, of overloads too
    println(half(0.1), " ", half(3), " ", half(-0.5), " ", twice(0.1), " ", twice(0.1, 0.2), " ", tenth(), " ", third())
    // an operand beside an f128: the literal is an f128, an f64 variable its own value
    let one:f128 = 1
    var w:f64 = 0.1
    println(one + 0.1, " ", 0.1 + one, " ", one - 0.1, " ", one * 0.1, " ", one / 0.1)
    println(one + w, " ", one * w)
    let t:f128 = 0.1
    println(t == 0.1, " ", 0.1 == t, " ", t < 0.2, " ", t != 0.1, " ", t == w, " ", t + t + t == 0.3, " ", t * 3 == 0.3)
    var acc:f128 = 1
    acc += 0.1
    acc *= 0.5
    acc -= 0.05
    acc /= 0.25
    println(acc, " ", one > 0.5 ? one : 0.5, " ", one < 0.5 ? one : 0.5)
    // f128(0.1) is the literal; of a variable, or of a literal said to be an f64, the f64's
    println(f128(0.1), " ", float128(-0.1), " ", f128(w), " ", f128(0.1:f64), " ", f128(0.1) == f128("0.1"), " ", f128(0.1) == f128(w))
    // in an Array, a Dictionary and an Optional
    var ys = Array<f128>([0.1, 3])
    ys += 0.5
    var dd = Dictionary<String, f128>()
    dd["a"] = 0.1
    var o:f128? = 0.1
    var bs = Array<box>([{0.1, 1}])
    println(ys, " ", dd, " ", o, " ", bs)
    return 0
}
// out: 0.100000000000000000000000000000000005 -0.100000000000000000000000000000000005 3.0 0x3ffb999999999999 0x999999999999999a
// out: 1e+40 3.0 1000.00009999999999999999999999999997 15.0 5.0 255.0
// out: inf -inf nan 0.100000000000000000000000000000000005 -2.5
// out: 1.18973149535723176508575932662800702e+4932 inf 6.47517511943802511092443895822764655e-4966 0.0
// out: 0.29999999999999999999999999999999999 {a: 0.699999999999999999999999999999999961, n: 2} [0.29999999999999999999999999999999999, 0.20000000000000000000000000000000001] 0.5
// out: 0.0500000000000000000000000000000000024 1.5 -0.25 0.20000000000000000000000000000000001 0.300000000000000000000000000000000039 0.100000000000000000000000000000000005 0.333333333333333333333333333333333317
// out: 1.10000000000000000000000000000000008 1.10000000000000000000000000000000008 0.900000000000000000000000000000000019 0.100000000000000000000000000000000005 10.0
// out: 1.1000000000000000055511151231257827 0.100000000000000005551115123125782702
// out: true true true false false false false
// out: 2.0 1.0 0.5
// out: 0.100000000000000000000000000000000005 -0.100000000000000000000000000000000005 0.100000000000000005551115123125782702 0.100000000000000005551115123125782702 true false
// out: [0.100000000000000000000000000000000005, 3.0, 0.5] {"a": 0.100000000000000000000000000000000005} some(0.100000000000000000000000000000000005) [{a: 0.100000000000000000000000000000000005, n: 1}]

// f128 is IEEE 754's binary128 (#811), the prelude's, with no import: the
// same bits on every platform, made of integers, an f64, an f32 or text,
// converted to them, compared, and shown as text, every digit of 36
struct box { a:f128, n:i64 }
let pass(x:f128):float128 { x }

let main():i32 {
    // made of numbers, exactly, and of text, the nearest
    var n:i32 = -7
    var u:u8 = 9
    var d:f64 = 0.25
    var f:f32 = 0.5
    println(f128(3), " ", f128(n), " ", f128(u), " ", f128(d), " ", f128(f), " ", f128(1.5), " ", float128(2))
    var tenth:f64 = 0.1
    println(f128(tenth))
    println(f128("0.1"), " ", f128("1e40"), " ", f128("123456.789"), " ", f128("0x1.8p1"), " ", f128(" -2.5 "))
    println(f128("1e-5"), " ", f128("0.0001"), " ", f128("10384593717069655257060992658440192"), " ", f128("10384593717069655257060992658440193"))
    println(f128("inf"), " ", f128("-Infinity"), " ", f128("NaN"), " ", f128("x"), " ", f128("1.5x"), " ", f128(""), " ", f128("-0"))
    var s:String = $"2.5"
    println(f128(&s), " ", f128(u64.max), " ", f128(i128.min), " ", f128(u128.max))
    // its greatest, its least, and past them
    println(f128("1.18973149535723176508575932662800702e4932"), " ", f128("1.2e4932"), " ", f128("6.5e-4966"), " ", f128("3e-4966"))
    // to numbers: the nearest f64 and f32, the integers toward zero, their limits past them
    let x = f128("0.1")
    println(f64(x), " ", x.f64, " ", f32(x), " ", f128("1e400").f64, " ", f128("1e-320").f64, " ", f128("1e-400").f64)
    println(i64(f128("-2.9")), " ", f128("1e30").i64, " ", f128("-1e30").i64, " ", f128("1e30").u64, " ", f128(-1).u64, " ", f128.nan.i64)
    println(f128("1e30").i128, " ", f128("1e30").u128, " ", i32(f128(-300)), " ", f128(-300).i8, " ", u16(f128(70000)), " ", f128(300).u8)
    println(f128(9007199254740993), " ", f128(9007199254740993).f64)
    // compared: a NaN equals nothing, the zeros are equal
    let a = f128(2.5)
    let b = f128(3)
    println(a < b, " ", a > b, " ", a <= b, " ", a >= a, " ", a == b, " ", a != b, " ", -a < a)
    println(f128.nan == f128.nan, " ", f128.nan != f128.nan, " ", f128.nan < a, " ", f128.zero == -f128.zero, " ", f128.infinity > b, " ", -f128.infinity < b)
    println(f128.zero, " ", -f128.zero, " ", f128.infinity, " ", f128.nan, " ", f128.nan.isNaN, " ", f128.infinity.isInfinite, " ", a.isFinite, " ", a.isNaN)
    // its text, its bits, its name
    println(`${a} ${-a}`, " ", a.string, " ", a.cstr, " ", a.typename, " ", a.size, " ", a.hi.hex, " ", a.lo.hex)
    // a plain value: in a struct, an array, an Array, a Dictionary, an Optional; zero with no value
    var bx:box = {f128(1.5), 2}
    var xs:[f128](2) = [f128(1.5), f128(2.5)]
    var ys = Array<f128>()
    ys += f128("0.5")
    var dd = Dictionary<String, f128>()
    dd["a"] = a
    var o:f128? = b
    var z:f128
    println(bx, " ", xs, " ", ys, " ", dd, " ", o, " ", z, " ", pass(b))
    var k:Kelvin.f128 = Kelvin.f128("2.5")
    println(k == a)
    return 0
}
// out: 3.0 -7.0 9.0 0.25 0.5 1.5 2.0
// out: 0.100000000000000005551115123125782702
// out: 0.100000000000000000000000000000000005 1e+40 123456.788999999999999999999999999999 3.0 -2.5
// out: 9.99999999999999999999999999999999966e-06 9.99999999999999999999999999999999966e-05 10384593717069655257060992658440192.0 10384593717069655257060992658440192.0
// out: inf -inf nan nan nan nan -0.0
// out: 2.5 18446744073709551615.0 -1.70141183460469231731687303715884106e+38 3.40282366920938463463374607431768211e+38
// out: 1.18973149535723176508575932662800702e+4932 inf 6.47517511943802511092443895822764655e-4966 0.0
// out: 0.10000000000000001 0.10000000000000001 0.100000001 inf 9.9998886718268301e-321 0.0
// out: -2 9223372036854775807 -9223372036854775808 18446744073709551615 0 0
// out: 1000000000000000000000000000000 1000000000000000000000000000000 -300 -128 65535 255
// out: 9007199254740993.0 9007199254740992.0
// out: true false true true false true true
// out: false true false true true true
// out: 0.0 -0.0 inf nan true true true false
// out: 2.5 -2.5 2.5 2.5 f128 16 0x4000400000000000 0x0
// out: {a: 1.5, n: 2} [1.5, 2.5] [0.5] {"a": 2.5} some(3.0) 0.0 3.0
// out: true

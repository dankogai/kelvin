// An f128 takes any number where a type is written, and goes where any number is written, as an
// f64 does (#844), the user's answer: a declaration, an assignment, an argument, a result, a member,
// an element, a Dictionary's value, an Optional's, a choice's arm, x as T and x:T, each converted
// as C converts an int where a double goes: f128(n), and x.f64, x.i32, x.bool, the nearest. A
// function that takes an f128 takes a number where none of its overloads takes it as it is, so sin(n)
// of an i32 is still the f64's. Arithmetic of one type is converted too, d * 2; of literals alone,
// 0.1 + 0.2, it stays an error (#813). And String(x) and "1.5".f128.
let half(v:f128):f128 { v / 2 }
let twice(v:f64):f64 { v * 2 }
let small(v:i32):i32 { v + 1 }
let three():f128 { 3 }
let back(x:f128):f64 { x }
let over(v:f128):f128 { v * 2 }
let over(s:cstr):i64 { 1 }
let under(v:f64):f64 { v / 2 }
let under(s:cstr):i64 { 2 }
struct pt { x: f128; y: f64 }
let main():i32 {
    let n:i32 = 7
    let d:f64 = 0.1
    let u:u8 = 200
    let b = true
    var x:f128 = n
    var y:f128 = d
    var z:f128 = b
    println(x, " ", y, " ", z, " ", half(n), " ", half(d))
    println(twice(x), " ", small(x), " ", three(), " ", back(y), " ", over(n), " ", over("a"), " ", under(x), " ", under("b"))
    var e:f64 = x
    var k:i64 = f128("-2.9")
    var t:bool = x
    var w:u8 = f128(300)
    println(e, " ", k, " ", t, " ", w)
    x = u
    e = y
    println(x, " ", e, " ", n as f128, " ", x as i32, " ", y as f32)
    println(1.5:f128, " ", nan:f128, " ", (0.1:f64):f128)
    var p:pt = {n, d}
    p.x = u
    p.y = x
    var xs = Array<f128>()
    xs.append(n)
    xs.append(d)
    xs[0] = u
    var a:[f128](2) = [n, d]
    a[1] = n
    var dict = Dictionary<String, f128>()
    dict["k"] = n
    var o:f128? = none
    o = n
    let c = n > 3
    let v = c ? x : n
    println(p, " ", xs, " ", a[0], " ", a[1], " ", dict, " ", o, " ", v)
    var wd:f128 = d * 2
    var wn:f128 = n + 1
    var neg:f64 = -x
    var tri:i64 = x * 3
    println(wd, " ", wn, " ", neg, " ", tri)
    let s = $"0.1"
    println(String(x), " ", "1.5".f128, " ", s.f128, " ", f128(&s), " ", x.f128, " ", n.f128)
    return 0
}
// out: 7.0 0.100000000000000005551115123125782702 1.0 3.5 0.0500000000000000027755575615628913511
// out: 14.0 8 3.0 0.10000000000000001 14.0 1 3.5 2
// out: 7.0 -2 true 255
// out: 200.0 0.10000000000000001 7.0 200 0.100000001
// out: 1.5 nan 0.100000000000000005551115123125782702
// out: {x: 200.0, y: 200.0} [200.0, 0.100000000000000005551115123125782702] 7.0 7.0 {"k": 7.0} some(7.0) 200.0
// out: 0.200000000000000011102230246251565404 8.0 -200.0 600
// out: 200.0 1.5 0.100000000000000000000000000000000005 0.100000000000000000000000000000000005 200.0 7.0

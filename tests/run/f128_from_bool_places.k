// a bool of any shape where an f128 goes, of the places #846's runs left
// out (#852): a result, a member, a Dictionary's value, a choice of two
// bools, a method's argument, a member and an element set, and f128(b)
struct P { x:f128 }
extend P { let twice(v:f128):f128 { return v * 2 } }
let less(a:i64, b:i64):f128 { return a < b }
let main():int32 {
    let a = 1
    let c = true
    println(less(1, 2), " ", less(2, 1))
    let p:P = {a < 2}
    println(p.x, " ", p.twice(a == 1))
    var d = Dictionary<String, f128>()
    d["k"] = a < 2
    println(d)
    let x:f128 = c ? true : false
    println(x, " ", f128(a < 2))
    var q:P = {1.0}
    q.x = a > 2
    var v:[f128] = [1.0, 2.0]
    v[1] = !c || a == 1
    println(q.x, " ", v)
    return 0
}
// out: 1.0 0.0
// out: 1.0 2.0
// out: {"k": 1.0}
// out: 1.0 1.0
// out: 0.0 [1.0, 1.0]

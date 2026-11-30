// volatile of a struct, and const volatile of what is no pointer (#806):
// read by kelvinc and by kc alike (#729), and tried by no test until now
struct pair { a:int64, b:int64 }
let sum(p:pair):int64 { return p.a + p.b }
let main():int32 {
    var s:volatile pair = {1, 2}
    s.a = 3
    let k:const volatile int64 = 5
    var v:volatile int64 = 7
    v += 1
    var d = v
    var t = s
    t.b = 9
    println(s.a + s.b, " ", k, " ", v, " ", d.typename, " ", sum(t), " ", s.b)
    return 0
}
// out: 5 5 8 i64 12 2

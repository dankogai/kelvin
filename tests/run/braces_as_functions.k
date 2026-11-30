// braces where a function goes are its body, by the type wanted, as
// kelvinc reads them (#32): an argument, an assignment, a member, an
// element, an entry and a return, of statements and of parameters
// too; given to an overloaded function, one of no parameters. kc, whose parser does not know the type, tells a body by what
// it holds, and a list by where it goes (#808); it said this is no
// function, where () goes
var n:int64 = 0
struct act { f:() }
typealias thunk = ():int64
let run(f:()) { f() }
let runp(f:():int64):int64 { return f() }
let take(f:(int64):int64):int64 { return f(1) }
let two(f:(), g:()) { f(); g() }
let mk():thunk { return { 9 } }
let over(f:()) { f() }
let over(k:int64) { println("over ", k) }
let main():int32 {
    run({ println("r") })
    run({ n += 1 })
    run({
        println("a")
        println("b")
    })
    run({ n = n + 5; println(n) })
    println(runp({ 7 }), " ", runp({ return 9 }), " ", take({ 5 }))
    println(runp({
        let k:int64 = 3
        return k * 2
    }))
    two({ println("f") }, { println("g") })
    run({ run({ println("in") }) })
    run({ println("c1"), println("c2") })
    run({ })
    var t:() := { println("t0") }
    t := { println("t1") }
    t()
    var a:act = {{ println("m") }}
    a.f()
    a.f := { println("m2") }
    a.f()
    var xs:$[()] = $[{ println("e0") }]
    xs += { println("e1") }
    xs.append({ println("e2") })
    xs[0]()
    xs[1]()
    xs[2]()
    var d:${String: ()} = ${"k": { println("v") }}
    d["j"] = { println("w") }
    println(d.count)
    var fs:[()](1) = [{ println("fx") }]
    fs[0]()
    println(mk()())
    over({ println("o") })
    over({ n += 1; println(n) })
    over(5)
    return 0
}
// out: r
// out: a
// out: b
// out: 6
// out: 7 9 5
// out: 6
// out: f
// out: g
// out: in
// out: c1
// out: c2
// out: t1
// out: m
// out: m2
// out: e0
// out: e1
// out: e2
// out: 2
// out: fx
// out: 9
// out: o
// out: 7
// out: over 5

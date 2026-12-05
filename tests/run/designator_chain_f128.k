// a designator of a member's member that is an f128, {.b.a = 0.1}: the
// literal read as an f128, exact to its 113 bits, and a choice of
// literals there each arm so, in kelvinc as in kc (#892)
struct box { a:float128 }
struct holder { b:box; n:int32 }
let main():int32 {
    let c = false
    let h:holder = {.b.a = 0.1, .n = 2}
    let k:holder = {.b.a = c ? 1 : 0.1}
    println(h.b.a, " ", h.n)
    println(k.b.a == h.b.a)
    return 0
}
// out: 0.100000000000000000000000000000000005 2
// out: true

// a designator of a member's member, {.p.x = 1.0}: built by kc as by
// kelvinc, each link a member of the one before, the value of the last's
// type (#877)
struct point { x:float64; y:float64 }
struct tagged { p:point; n:int32 }
struct pair { t:tagged; k:int32 }
let main():int32 {
    let t:tagged = {.p.x = 1.0, .n = 2}
    let q:pair = {.t.p.y = 3.0, .k = 4}
    var u:tagged = {.p.x = 5.0, .p.y = 6.0}
    let a:[tagged] = [{.p.y = 7.0}]
    println(t.p.x, " ", t.n, " ", q.t.p.y, " ", q.k)
    println(u.p.x + u.p.y, " ", a[0].p.y)
    u.n = 1
    return 0
}
// out: 1.0 2 3.0 4
// out: 11.0 7.0

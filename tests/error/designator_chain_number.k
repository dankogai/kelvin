// a designator through a number member, {.n.x = 1}: no member, as of a
// struct's, in both, where C's error came (#877)
struct point { x:float64 }
struct tagged { p:point; n:int32 }
let main():int32 {
    let t:tagged = {.n.x = 1}
    println(t.n)
    return 0
}
// error: 'x' is no member of i32

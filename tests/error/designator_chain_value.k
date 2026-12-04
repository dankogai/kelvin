// a designator of a member's member given a value of another kind,
// {.p.x = "a"}: the member's sentence, as kc says it, where kelvinc's C
// gave C's error (#877)
struct point { x:float64 }
struct tagged { p:point; n:int32 }
let main():int32 {
    let t:tagged = {.p.x = "a"}
    println(t.n)
    return 0
}
// error: 'x' of point is an f64, and this is text

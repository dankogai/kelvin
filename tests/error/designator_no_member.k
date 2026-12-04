// a designator of a name no field has, {.y = 1.0}: kc's sentence in
// both, where kelvinc's C gave C's error (#872)
struct point { x:float64 }
let main():int32 {
    let p:point = {.y = 1.0}
    println(p.x)
    return 0
}
// error: 'y' is no member of point

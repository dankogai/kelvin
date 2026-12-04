// a compound literal's designator of a name no field has, (point){.y =
// 1.0}: kc's sentence in both, at the name, where kelvinc's C gave C's
// error (#872, #873)
struct point { x:float64 }
let main():int32 {
    let p = (point){.y = 1.0}
    println(p.x)
    return 0
}
// error: 'y' is no member of point

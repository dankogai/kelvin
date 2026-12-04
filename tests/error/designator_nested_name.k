// a designator no field of a nested struct has: its Kelvin name,
// shape.size, in both, where kc said shape__size (#872)
struct shape {
    struct size { w:float64, h:float64 }
    k:int32
}
let main():int32 {
    let s:shape.size = {.d = 1.0}
    println(s.w)
    return 0
}
// error: 'd' is no member of shape.size

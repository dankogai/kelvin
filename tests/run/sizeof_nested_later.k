// sizeof of a nested type of a struct written after main, Late.inner and
// Late.a.b: built by kc as by kelvinc, as of one written before, where kc
// said expected ')' at the '.' (#899)
let main():int32 {
    println(sizeof(Late.inner), " ", sizeof(Late.a.b))
    var v:Late.inner = {2.5}
    println(v.x)
    return 0
}
struct Late {
    struct inner { x:float64 }
    struct a { struct b { x:float64; y:float64 } }
    k:int32
}
// out: 8 16
// out: 2.5

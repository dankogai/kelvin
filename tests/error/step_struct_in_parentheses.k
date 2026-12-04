// (p)++ of a struct: '++' is for pointers, the type by Kelvin's name, no
// struct before it, in both compilers, where kc said a C cast (#887)
struct pt { x:f64 }
let main():int32 {
    var p:pt = {1.0}
    (p)++
    println(p.x)
    return 0
}
// error: '++' is for pointers, and this is pt: write 'x += 1'

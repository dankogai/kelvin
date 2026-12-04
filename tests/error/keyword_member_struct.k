// a keyword after '.' of a struct, p.if, names no member, as no field
// can be named by one: kelvinc's sentence in kc too, where kc said
// point has no member 'if': its fields are x and y (#867)
struct point { x:int32; y:int32 }
let main():int32 {
    let p:point = {1, 2}
    println(p.if)
    return 0
}
// error: expected a member or method name, found 'if'

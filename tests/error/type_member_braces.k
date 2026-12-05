// (shape.nosuch){1.0}, a member a type has not in parentheses before
// braces: the member's sentence at the type's name in kc as in kelvinc,
// where kc said expected ')' (#898)
struct shape {
    struct size { w:float64; h:float64 }
    k:int32
}
let main():int32 {
    println((shape.nosuch){1.0})
    return 0
}
// error: 'shape' is a type, and has no member 'nosuch'

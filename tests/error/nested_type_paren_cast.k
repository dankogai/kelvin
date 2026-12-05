// (shape.size){...}: a nested type's path in parentheses is C's cast, in
// kc as in kelvinc, where kc said 'q' needs a type (#895)
struct shape {
    struct size { w:f64, h:f64 }
    k:int32
}
let main():int32 {
    let q = (shape.size){1.0, 2.0}
    println(q.w)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

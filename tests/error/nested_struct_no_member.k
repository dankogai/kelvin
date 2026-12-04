// a member a nested struct has not names the struct by its path,
// shape.size, in kc too, where kc said shape__size (#879)
struct shape {
    struct size { w:f64, h:f64 }
    k:i32
}

let main():int32 {
    let s:shape.size = {1.0, 2.0}
    println(s.d)
    return 0
}
// error: shape.size has no member 'd': its fields are w and h

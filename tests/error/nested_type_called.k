// shape.inner(1), a nested struct's name called: the sentence of a
// top-level one's, by its path, at its first name, where C's error
// came (#886)
struct shape {
    struct inner { w:f64 }
    k:i32
}
let main():int32 {
    let v:shape.inner = shape.inner(1)
    println(v.w)
    return 0
}
// error: 'shape.inner' is a struct, not a function: write a value of it in braces, '{...}'

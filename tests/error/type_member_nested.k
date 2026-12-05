// shape.inner.size, an attribute read of a nested type's name: the
// type by its path, at its first name, the example value its own name's
// first letter, 'i.size', in both compilers (#892)
struct shape {
    struct inner { w:f64 }
    k:i32
}
let main():int32 {
    println(shape.inner.size)
    return 0
}
// error: 'shape.inner' is a type: '.size' is read of a value of it, as 'i.size'

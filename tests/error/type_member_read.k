// P.size, an attribute a value of P has, read of the type's own name: a
// value's, at the type's name, where C's error came (#887)
struct P { x:f64 }
let main():int32 {
    println(P.size)
    return 0
}
// error: 'P' is a type: '.size' is read of a value of it, as 'p.size'

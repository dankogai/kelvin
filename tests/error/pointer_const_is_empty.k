// q.isEmpty of a let's pointer, a const P^: the type by Kelvin's
// spelling, const P^, in kelvinc as in kc, where kelvinc said const
// struct P^ (#901)
struct P { x:f64 }
let main():int32 {
    let p:P = {1.0}
    let q := &p
    println(q.isEmpty)
    return 0
}
// error: '.isEmpty' is a property of collections and iterators, and this is const P^, a pointer: write 'p^.isEmpty' of what it points to

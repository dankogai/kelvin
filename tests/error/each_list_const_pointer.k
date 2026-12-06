// for over a let's pointer to a struct with no next: const P^ and const
// P by Kelvin's spelling in both, where kelvinc said const struct P^ and
// kc struct const P^ (#901)
struct P { x:f64 }
let main():int32 {
    let p:P = {1.0}
    let q := &p
    for n in q {
        println(n^.x)
    }
    return 0
}
// error: for over const P^: a list is followed through a pointer field named next, and const P has none

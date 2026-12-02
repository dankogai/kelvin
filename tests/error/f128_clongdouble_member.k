// error: 'x' of Box is an f128, and this is a clongdouble: the two do not mix, C's long double being of the platform's size; convert it, as in 'f128(q)'
// a clongdouble where an f128 member goes (#847), which kc built, the member's bits made of the long double's
struct Box { x:f128 }

let main():i32 {
    let q:clongdouble = 1.5
    let b:Box = {q}
    println(b.x)
    return 0
}

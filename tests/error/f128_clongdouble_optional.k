// error: case 'some' of f128? holds an f128, and this is a clongdouble: the two do not mix, C's long double being of the platform's size; convert it, as in 'f128(q)'
// a clongdouble where an f128? goes (#847): the whole sentence in kc too
let main():i32 {
    let q:clongdouble = 1.5
    let o:f128? = q
    println(o!)
    return 0
}

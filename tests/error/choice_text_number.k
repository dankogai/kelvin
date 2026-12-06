// c ? "a" : 1, text beside a number, which kelvinc and kc built and
// printed: of no common type, the user's answer; c ? "a" : 0, C's null
// pointer, builds as before (#900)
let main():int32 {
    let c = true
    println(c ? "a" : 0)
    println(c ? "a" : 1)
    return 0
}
// error: a choice's two values are of one type, and these are cstr and i64

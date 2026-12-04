// false where a cf64 goes is a bool, in both, where kelvinc said a
// number and kc gave C's error (#879)
let main():int32 {
    let z:cf64 = false
    println(z)
    return 0
}
// error: 'z' is a cf64, and this is a bool

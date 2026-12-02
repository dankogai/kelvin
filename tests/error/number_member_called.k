// a number's member called that no type has is the member's sentence in
// both compilers (#850), where kc said this method is not known
let main():int32 {
    let n:i64 = 3
    println(n.nosuch())
    return 0
}
// error: i64 has no member 'nosuch'

// an @ in a type starts no token: kelvinc's sentence in kc too, where
// kc said expected ';' or a new line before '@' (#870, kept by the
// review #871)
let main():int32 {
    let x:int64@ = 1
    println(x)
    return 0
}
// error: unexpected character '@'

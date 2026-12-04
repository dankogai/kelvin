// an @ starts no token: kelvinc's sentence in kc too, where kc said
// expected ';' or a new line before '@' (#870)
let main():int32 {
    var x = 1
    x @= 2
    println(x)
    return 0
}
// error: unexpected character '@'

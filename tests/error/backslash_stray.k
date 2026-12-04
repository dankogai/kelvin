// a backslash where no string holds it starts no token: kelvinc's
// sentence in kc too, where kc said expected ';' or a new line before
// '\' (#870)
let main():int32 {
    let x = 1 \ 2
    println(x)
    return 0
}
// error: unexpected character '\'

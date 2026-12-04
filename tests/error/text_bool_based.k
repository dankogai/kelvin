// bool("1", 2): bool reads no text, said of the text first, in both
// compilers, where kc said the base's sentence (#887)
let main():int32 {
    let b = bool("1", 2)
    println(b)
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

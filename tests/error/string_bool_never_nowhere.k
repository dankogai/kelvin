// bool(s) and s.bool of a String: it is never nowhere, as a literal is
// not, so the literal's sentence in both, where kelvinc built it, always
// true, and kc's C failed (#894)
let main():int32 {
    let s:String = ""
    println(s.bool)
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

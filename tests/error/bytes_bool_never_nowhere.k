// bool(b) and b.bool of a Bytes: it is never nowhere, as a String is not,
// so the literal's sentence in both, where kelvinc built it, always true,
// and kc's C failed (#894)
let main():int32 {
    let b = Bytes("")
    println(b.bool)
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

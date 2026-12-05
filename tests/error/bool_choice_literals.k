// (c ? "a" : "b").bool, a choice of two literals, never nowhere, as
// "a".bool, in kc as in kelvinc, where kc built it (#898)
let main():int32 {
    let c = true
    println((c ? "a" : "b").bool)
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

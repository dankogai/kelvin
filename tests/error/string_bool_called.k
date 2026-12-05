// s.bool() of a String: bool reads no text, as "1".bool() says it,
// where both said to read text in a base with bool(text, base) (#896)
let main():int32 {
    let s = $"1"
    println(s.bool())
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

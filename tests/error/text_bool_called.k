// "1".bool(), as "1".bool says it: bool reads no text, where both told of
// a bool(text, base) there is not (#887)
let main():int32 {
    println("1".bool())
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

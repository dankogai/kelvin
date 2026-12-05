// b.bool() of a Bytes: never nowhere, as bool(b) and b.bool are, in
// both, where kelvinc said read text in a base and kc a Bytes has no
// method 'bool' (#898)
let main():int32 {
    let b = Bytes("12")
    println(b.bool())
    return 0
}
// error: bool(...) reads no text, and this text is never nowhere, so it would always be true

// b.i64, b.f64 and b.u8 of a Bytes read its text, as a String's do, in
// kc as in kelvinc, where kc said a Bytes has no member 'i64'; a choice
// of text that may be nowhere, (c ? "a" : nowhere).bool and of cstrs,
// built by both, where kelvinc said never nowhere (#898)
let main():int32 {
    let b = Bytes("12")
    println(b.i64)
    println(b.f64)
    println(b.u8)
    let c = true
    let s:cstr := "a"
    let t:cstr := "b"
    println((c ? "a" : nowhere).bool)
    println((c ? s : t).bool)
    println((!c ? s : nowhere).bool)
    return 0
}
// out: 12
// out: 12.0
// out: 12
// out: true
// out: true
// out: false

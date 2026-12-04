// a converter of text called, in a let of no type: the converter's
// sentence first in kc, as kelvinc says it, where kc said 'b' needs a
// type (#888)
let main():int32 {
    let b = "1".i64()
    println(b)
    return 0
}
// error: '.i64' takes no arguments: read text in a base with i64(text, base)

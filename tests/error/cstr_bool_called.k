// s.bool() of a cstr variable: its attribute's sentence, s.bool being
// true where s is not nowhere, where both said to read text in a base
// with bool(text, base) (#896)
let main():int32 {
    let s := "abc"
    println(s.bool())
    return 0
}
// error: '.bool' takes no arguments: read it as '.bool', with no parentheses

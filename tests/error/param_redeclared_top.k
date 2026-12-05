// a local of a function's top block named as its parameter: declared
// already, at the local's name, in both, the user's answer, where C said a
// redefinition (#895)
let f(a:int32):i64 {
    var a:i64 = 40
    return a
}
let main():int32 {
    println(f(1))
    return 0
}
// error: 'a' is declared already in this block

// a name declared nowhere, read where no C header is imported and no C of
// the program's own comes before it, is Kelvin's error at the name in both
// compilers, where C's undeclared identifier came, and of 'let x = nope + 1'
// 'x' needs a type (#890)
let main():int32 {
    let x = nope + 1
    println(x)
    return 0
}
// error: 'nope' is declared nowhere

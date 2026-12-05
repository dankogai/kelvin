// a float's property given where a cstr parameter goes (#889): the
// parameter's sentence at the member's name in both compilers, where kc
// said it at the '.' (#892)
let takes(s:cstr):i64 { return 1 }
let main():int32 {
    var x = 1.5
    println(takes(x.abs))
    return 0
}
// error: 's' of 'takes' is a cstr, and this is f64

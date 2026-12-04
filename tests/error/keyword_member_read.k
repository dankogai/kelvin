// a keyword after '.', x.int, names no member: kelvinc's sentence in kc
// too, where kc said f64 has no member 'int' (#867)
let main():int32 {
    let x = 1.5
    println(x.int)
    return 0
}
// error: expected a member or method name, found 'int'

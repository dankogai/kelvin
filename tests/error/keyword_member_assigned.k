// a keyword after '.' where a value is set, x.int = 2, names no member
// in both, where kc said f64 has no member 'int' (#867, kept by the
// review #868)
let main():int32 {
    var x = 1.5
    x.int = 2
    println(x)
    return 0
}
// error: expected a member or method name, found 'int'

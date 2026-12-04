// (a, p)++ of a pointer p: what ',' gives is a value, as of (a, p) += 1,
// in both compilers, where C's error came (#887)
let main():int32 {
    var a:f64 = 1
    var p:f64^ := &a
    (a, p)++
    println(a)
    return 0
}
// error: what ',' gives is a value, and no place to set: '++' sets a variable, a member, an element or 'p^'

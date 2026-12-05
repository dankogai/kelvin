// q^.count of an i64^: kelvinc's sentence in kc, where kc said i64 has
// no member 'count' (#889)
let main():int32 {
    var a = 1
    var q:i64^ := &a
    let t:cstr := q^.count
    println(t)
    return 0
}
// error: '.count' is a property of arrays, and this is i64

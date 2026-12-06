// q.count of an i64^: kelvinc's arrays' sentence in kc too, where kc
// said i64^ has no member 'count' (#901)
let main():int32 {
    var n = 1
    let q := &n
    println(q.count)
    return 0
}
// error: '.count' is a property of arrays, and this is i64^, a pointer: an array passed to a function is one, so its count is passed beside it

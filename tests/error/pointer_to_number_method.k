// r.len() of an i64^, a pointer to no record: kelvinc's sentence in kc
// too, where kc said this method is not known (#887)
let main():int32 {
    var i:i64 = 3
    var r:i64^ := &i
    r.len()
    return 0
}
// error: i64^ has no member 'len'

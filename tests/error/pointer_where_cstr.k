// a pointer that is no u8^ or i8^ is no cstr (#795), as kelvinc says
// it: kc took any pointer and built this
let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    var c:cstr := p
    return 0
}
// error: 'c' is a cstr, and this is i64^

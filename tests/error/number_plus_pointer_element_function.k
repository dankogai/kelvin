// a number plus a pointer is the pointer's type where a function is
// the element (#794): kelvinc built it, and kc said a number, its
// type of a binary being its left operand's
let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    var a:$[(int64):int64] = $[]
    a += 1 + p
    return 0
}
// error: an element of Array<(i64):i64> is a (i64):i64, and this is i64^

// pointer arithmetic where a number goes is no number (#795): C's
// error in both, incompatible pointer to integer conversion
let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    var n:int64 = p + 1
    return 0
}
// error: 'n' is an i64, and this is i64^

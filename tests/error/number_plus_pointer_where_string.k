// a number plus a pointer is the pointer's type (#795): kelvinc left it
// to C, and kc said a number, its type of a binary being its left
// operand's
let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    var s:String = 1 + p
    return 0
}
// error: 's' is a String, and this is i64^

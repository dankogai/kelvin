// pointer arithmetic where a function goes is the pointer it is (#794),
// as kc says it: kelvinc built it, C warning of incompatible pointer
// types
let take(f:(int64):int64):int64 { return f(1) }

let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    println(take(p + 1))
    return 0
}
// error: this is i64^, where (i64):i64 goes

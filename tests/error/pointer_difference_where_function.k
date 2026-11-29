// two pointers' difference where a function goes is a number (#794):
// C's error in kelvinc, and a pointer in kc's words
let take(f:(int64):int64):int64 { return f(1) }

let main():int32 {
    var x:int64 = 1
    var p:int64^ := &x
    println(take(p - p))
    return 0
}
// error: this is a number, where (i64):i64 goes

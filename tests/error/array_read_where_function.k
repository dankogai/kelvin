// a fixed array read where a function goes is its first element's
// address, i64^ (#794), as kelvinc names it: kc said [i64](2)
let take(f:(int64):int64):int64 { return f(1) }

let main():int32 {
    var b:[int64](2) = [1, 2]
    println(take(b))
    return 0
}
// error: this is i64^, where (i64):i64 goes

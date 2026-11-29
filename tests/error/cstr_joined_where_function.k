// + of a cstr and text joins no Strings, where a function goes too
// (#796): kc said this is cstr, where (i64):i64 goes
let take(f:(int64):int64):int64 { return f(1) }

let main():int32 {
    var s:cstr := "abc"
    println(take(s + "x"))
    return 0
}
// error: '+' joins Strings, and a cstr is not one (#282): make one a String, as in '$"a" + "b"'

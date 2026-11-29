// a cstr is no cursor where a function goes too (#796), as kelvinc
// says it where it reads s + 1: kc said this is cstr, where (i64):i64
// goes
let take(f:(int64):int64):int64 { return f(1) }

let main():int32 {
    var s:cstr := "abc"
    println(take(s + 1))
    return 0
}
// error: a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step a 'var p:u8^ := s'

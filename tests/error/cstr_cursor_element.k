// a cstr is no cursor where an element goes (#796): kc said an element
// of Array<i64> is an i64, and this is cstr
let main():int32 {
    var s:cstr := "abc"
    var a:$[int64] = $[s + 1]
    return 0
}
// error: a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step a 'var p:u8^ := s'

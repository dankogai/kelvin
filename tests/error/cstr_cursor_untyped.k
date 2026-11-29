// a cstr is no cursor in a declaration of no type written (#796): kc
// said 'n' needs a type
let main():int32 {
    var s:cstr := "abc"
    var n = s - s
    return 0
}
// error: a cstr is text, not a cursor (#52): walk it with 'for c in s', index it, or step a 'var p:u8^ := s'

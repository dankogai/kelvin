// a Set has no .cstr: kelvinc says kc's sentence (#858), where C's error
// came
let main():int32 {
    var s = Set<int64>()
    s.insert(1)
    println(s.cstr)
    return 0
}
// error: a Set has no member 'cstr': see its properties and methods in documents/sets.md

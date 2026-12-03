// a Dictionary has no .cstr, as dictionaries.md has it: kelvinc says
// kc's sentence (#858), where C's error came
let main():int32 {
    var d = Dictionary<int64, int64>()
    d[1] = 2
    println(d.cstr)
    return 0
}
// error: a Dictionary has no member 'cstr': see its properties and methods in documents/dictionaries.md

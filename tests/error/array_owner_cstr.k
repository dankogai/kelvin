// an Array has no .cstr, as arrays.md has it: kelvinc says kc's sentence
// (#858), where C's error came of the runtime's struct
let main():int32 {
    var a = Array<int64>()
    a.append(1)
    println(a.cstr)
    return 0
}
// error: an Array has no member 'cstr': see its properties and methods in documents/arrays.md

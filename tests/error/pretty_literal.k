// .pretty of a literal: kelvinc names the literal's type, i64, as kc
// does, where it said a value kelvinc cannot see (#884)
let main():int32 {
    println(1.pretty(2))
    return 0
}
// error: '.pretty' is the text, indented, of a struct, an enum with values, an Optional, a Result, an Array, a Dictionary, a Set or a fixed array; this is i64, whose text is '.cstr'

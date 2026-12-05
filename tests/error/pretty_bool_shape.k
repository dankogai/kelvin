// true.pretty(2): a bool by its shape, named so in kelvinc as in kc,
// where kelvinc said a value it cannot see (#895)
let main():int32 {
    println(true.pretty(2))
    return 0
}
// error: '.pretty' is the text, indented, of a struct, an enum with values, an Optional, a Result, an Array, a Dictionary, a Set or a fixed array; this is bool, whose text is '.cstr'

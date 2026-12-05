// (size_t){1} of a type of the C headers the prelude includes, stddef.h's,
// stdint.h's and stdlib.h's, is a compound literal with no header
// imported, as 'let q:size_t' takes the type; a name that is no type
// stays 'names no type' (#894)
let main():int32 {
    let q:size_t = (size_t){5}
    let d = (div_t){7, 2}
    println(q, " ", (int32_t){-1}, " ", (ptrdiff_t){3}, " ", (uint_fast8_t){7}, " ", d.quot)
    return 0
}
// out: 5 -1 3 7 7

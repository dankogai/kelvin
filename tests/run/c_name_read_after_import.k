// a name the program declares nowhere is left to C where a C header is
// imported before it (#890): EOF and RAND_MAX are C's, read as values; a
// global written after its read and a local of the name in a later
// function are the program's own
#import <stdio.h> as C
#import <stdlib.h> as C
let main():int32 {
    println(EOF, " ", RAND_MAX > 0, " ", later)
    println(more())
    return 0
}
var later:i64 = 7
let more():i64 {
    let n:i64 = 2
    return n * later
}
// out: -1 true 7
// out: 14

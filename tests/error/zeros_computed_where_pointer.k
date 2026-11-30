// zeros of a count computed at run time are no value in C where a
// pointer goes (#800), the user's answer: C's error in both, compound
// literal cannot be of variable-length array type
let main():int32 {
    var n:int64 = 2
    var q:int64^ := [int64](n)
    return 0
}
// error: [i64](n) of a count computed at run time is no value in C: declare the array, 'var a:[i64](n)', and give it

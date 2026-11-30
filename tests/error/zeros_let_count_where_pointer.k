// a let's count is computed too (#779): kelvinc built this where a C
// compiler folded the let's const, an extension (#800)
let main():int32 {
    let n:int64 = 2
    var q:int64^ := [int64](n)
    return 0
}
// error: [i64](n) of a count computed at run time is no value in C: declare the array, 'var a:[i64](n)', and give it

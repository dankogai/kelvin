// a [ inside $[ makes an Array, so zeros are no element there (#804),
// as kelvinc reads it: C's error of kc's C, an array is not assignable
let main():int32 {
    var a:$[int64^] = $[[int64](2)]
    return 0
}
// error: '[...]' here makes an Array, and an element of Array<i64^> is i64^

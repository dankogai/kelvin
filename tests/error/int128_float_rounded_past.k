// a float literal whose digits fit an i128 but whose double, 2^127, does
// not: refused as a literal past the range is, where each compiler built
// it and printed another number (#888)
let main():int32 {
    let x:i128 = 1.7014118346046923e38
    println(x)
    return 0
}
// error: 1.7014118346046923e38 does not fit i128, whose values are -170141183460469231731687303715884105728 to 170141183460469231731687303715884105727

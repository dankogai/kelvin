// a literal past an i128's range, as an i64's: refused in both compilers,
// where each built another number (#887)
let main():int32 {
    let x:i128 = 1e40
    println(x)
    return 0
}
// error: 1e40 does not fit i128, whose values are -170141183460469231731687303715884105728 to 170141183460469231731687303715884105727

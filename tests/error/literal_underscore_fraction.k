// an underscored literal with a fraction where an i64 goes: kc's error at
// its line and column, as kelvinc's, where kc's had no column (#889)
let main():int32 {
    let x:i64 = 1_000.5
    println(x)
    return 0
}
// error: 1000.5 has a fraction, and i64 has none: write an integer

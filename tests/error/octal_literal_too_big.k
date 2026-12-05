// 0o7_77 that does not fit an i8: at the literal's line:col in kc as in
// kelvinc, where kc's octal token had no column (#891)
let main():int32 {
    let x:i8 = 0o7_77
    println(x)
    return 0
}
// error: 0777 does not fit i8, whose values are -128 to 127

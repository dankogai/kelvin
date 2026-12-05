// (String){} and (Array){1}: a built-in type that is no number in
// parentheses before braces is C's cast in both, as it is called or alone,
// where kelvinc built (String){} and named Array's missing parameter (#891)
let main():int32 {
    let s = (String){}
    println(s)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

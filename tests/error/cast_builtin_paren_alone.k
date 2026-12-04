// a built-in type in parentheses, not called: C's cast in kc as in
// kelvinc, where kc said 's' needs a type (#888)
let main():int32 {
    let s = (String)
    println(s)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

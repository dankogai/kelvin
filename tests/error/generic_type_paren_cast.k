// (Array<i64>)(3): a type with parameters in parentheses is C's cast, in kc
// as in kelvinc, where kc said 's' needs a type (#895)
let main():int32 {
    let s = (Array<i64>)(3)
    println(s)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

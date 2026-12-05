// (void *)s: C's cast, and 'void' named, in kc as in kelvinc, where kc
// said a pointer's sentence (#895)
let main():int32 {
    let s:cstr := "a"
    let x := (void *)s
    println(x)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type; 'void' is not a Kelvin type, use any^ for C's void *; a function without a result omits ': type'

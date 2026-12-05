// (const char *)s: C's word in the type kelvinc reads, its sentence at the
// word in kc as in kelvinc, where kc said a pointer's (#895)
let main():int32 {
    let s:cstr := "a"
    let x := (const char *)s
    println(x)
    return 0
}
// error: 'char' is not a Kelvin type; use u8 (or i8)

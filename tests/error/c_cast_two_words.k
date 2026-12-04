// a C cast of two words, (unsigned long)d: kelvinc's sentence of the
// first word at the '(' in kc too, where kc said it expected ')' at the
// second (#880)
let main():int32 {
    let d = 1.5
    let x = (unsigned long)d
    println(x)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type; 'unsigned' is not a Kelvin type, use u8, u16, u32, u64 or u128

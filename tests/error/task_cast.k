// (Task)(1), a C cast of a built-in type: kelvinc's sentence in kc too,
// at its (, where kc said it expected an expression (#884)
let main():int32 {
    let t = (Task)(1)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

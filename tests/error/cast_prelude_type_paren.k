// a type of the prelude in parentheses, not called: C's cast in kelvinc
// as in kc, where kelvinc said 'BigInt' names its functions (#889)
let main():int32 {
    print((BigInt))
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

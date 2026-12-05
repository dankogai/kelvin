// a built-in type that takes a parameter, in parentheses and not called:
// C's cast in both, at its '(', where kelvinc named the missing parameter
// and kc said 's' needs a type, or of a Set expected an expression (#889)
let main():int32 {
    let s = (Set)
    println(s)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

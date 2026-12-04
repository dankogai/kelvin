// (String)(1), a built-in type's name in parentheses before '(': C's
// cast, as (P)(1.0) is, in both compilers, where kc built it (#887)
let main():int32 {
    let s = (String)(1)
    println(s)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

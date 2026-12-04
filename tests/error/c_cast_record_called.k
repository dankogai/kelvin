// a program's struct in parentheses called, (P)(1.0): C's cast, as
// kelvinc says it, in kc too, where kc said P is no function (#880)
struct P { x:f64 }
let main():int32 {
    let p = (P)(1.0)
    println(p.x)
    return 0
}
// error: C casts are not Kelvin: write 'v as T', or 'T(v)' for a built-in type

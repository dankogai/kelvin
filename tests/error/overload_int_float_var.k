// an f64 beside an operator whose overload takes an i64, z * d of a
// ci64: refused in both, the user's answer, where C cut it (#878)
let main():int32 {
    let d = 1.5
    let z = ci64(1, 2) * d
    println(z)
    return 0
}
// error: '*' of ci64 takes an i64 here, and this is an f64: write i64(d) to cut it

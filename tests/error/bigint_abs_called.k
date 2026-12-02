// error: 'abs' is an attribute of BigInt: read it as '.abs', with no parentheses
// an attribute called (#848), the user's answer: its sentence, as x.sign() of an f128 has it, where kelvinc built
// b.abs() by C's _Generic, an abs() method being another type's; only an f128's x.abs() is read, as an f64's
let main():i32 {
    let b = BigInt(-5)
    println(b.abs())
    return 0
}

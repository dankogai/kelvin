// a literal with a fraction beside a ci128's operator is refused, as a
// ci64's is (#878), where C cut it to 1; and where an i128 goes (#885)
let main():i32 {
    let z = ci128(1, 2)
    println(z + 1.5)
    return 0
}
// error: 1.5 has a fraction, and i128 has none: write an integer

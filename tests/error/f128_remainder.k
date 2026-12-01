// error: no operator % takes f128 and i64: define one, as in 'let %(a:f128, b:i64):... { ... }'
let main():i32 {
    let x = f128(7)
    println(x % 2)
    return 0
}

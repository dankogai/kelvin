// a ci128 and a ci64 do not mix: convert one, ci128(z) or ci64(z) (#830)
let main():int32 {
    let z = ci128(1, 2) + ci64(1, 2)
    return 0
}
// error: no operator + takes ci128 and ci64

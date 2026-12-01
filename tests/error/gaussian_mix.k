// a ci64 and a cf64 do not mix: convert one (#819)
let main():int32 {
    let z = ci64(1, 2) + cf64(1.0, 2.0)
    return 0
}
// error: no operator + takes ci64 and cf64

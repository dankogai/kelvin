// a cf128 and a cf64 do not mix: convert one (#832)
let main():int32 {
    let z = cf128(1, 2) + cf64(1.0, 2.0)
    return 0
}
// error: no operator + takes cf128 and cf64

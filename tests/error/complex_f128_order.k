// a complex number has no order: == and != alone (#832)
let main():int32 {
    println(cf128(1, 2) < cf128(2, 3))
    return 0
}
// error: no operator < takes cf128 and cf128

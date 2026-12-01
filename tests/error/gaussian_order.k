// a Gaussian integer has no order: == and != alone (#819)
let main():int32 {
    println(ci64(1, 2) < ci64(2, 3))
    return 0
}
// error: no operator < takes ci64 and ci64

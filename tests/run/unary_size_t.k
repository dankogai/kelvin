// -, + and ~ of a size: -(sizeof(n)), ~z of a size_t z, -(s.count) of a
// String, a size_t, as sizeof(n) is, in both compilers (#897), where
// kelvinc said it needs a type and kc inferred an i64
let main():int32 {
    let n:int32 = 1
    let y = -(sizeof(n))
    let z = sizeof(n)
    let w = ~z
    let s = $"abc"
    let c = -(s.count)
    let back = -(-(sizeof(n)))
    println(y.typename, " ", y, " ", w, " ", c, " ", back)
    return 0
}
// out: size_t 18446744073709551612 18446744073709551611 18446744073709551613 4

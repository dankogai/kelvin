// f.count of a function: kelvinc's sentence in kc, where kc said this
// member is not known (#891)
let f(x:i64):i64 { return x }
let main():int32 {
    let t = f.count
    println(t)
    return 0
}
// error: '.count' is a property of arrays, and this is (i64):i64

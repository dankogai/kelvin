// 3.count of a literal: its i64 named in kelvinc as in kc, as a let
// infers it, where kelvinc named no type (#891)
let main():int32 {
    let t = 3.count
    println(t)
    return 0
}
// error: '.count' is a property of arrays, and this is i64

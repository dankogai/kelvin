// a method's own .cstr where its result is a number: said at the word
// cstr in kc as in kelvinc, where kc said it at the '.' (#881)
struct M { x:f64 }
let M.bad():f64 { return .cstr }
let main():int32 {
    let m:M = {1.0}
    println(m.bad())
    return 0
}
// error: 'M.bad' returns an f64, and this is cstr

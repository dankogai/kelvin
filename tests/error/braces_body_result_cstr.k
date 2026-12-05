// a body of one expression whose value is not the result's type: the
// sentence of return in kelvinc as in kc, where C's error came (#895)
struct P { x:f64 }
let f(p:P):cstr { p.size }
let main():int32 {
    var p:P
    println(f(p))
    return 0
}
// error: 'f' returns a cstr, and this is u64

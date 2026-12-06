// [(P.zero){1.0}]: what kelvinc expects at the '{' is what holds the
// parentheses, a list's ']', in kc too, where kc said expected ')' (#901)
struct P { x:f64 }
static let P.zero:P { (P){0.0} }
let main():int32 {
    var a = [(P.zero){1.0}]
    println(a[0].x)
    return 0
}
// error: expected ']', found '{'

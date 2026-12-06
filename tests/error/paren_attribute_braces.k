// (P.zero){1.0}, a type's own attribute in parentheses before braces:
// no compound literal, kelvinc's expected ';' in kc too, where kc said
// expected ')' (#901)
struct P { x:f64 }
static let P.zero:P { (P){0.0} }
let main():int32 {
    let v = (P.zero){1.0}
    println(v.x)
    return 0
}
// error: expected ';' or a new line before '{'

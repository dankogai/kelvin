// a name declared nowhere in a method's condition, beside its self and .x
// (#890): Kelvin's error at the name, where C's came at another column in
// each compiler
struct P { x:f64 }
let P.big():bool {
    if self.x > .x + limit { return true }
    return false
}
let main():int32 {
    let p:P = {1.0}
    println(p.big())
    return 0
}
// error: 'limit' is declared nowhere

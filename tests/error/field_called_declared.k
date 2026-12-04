// let y = .x(1) in a method: the field's sentence before the
// declaration's type is asked, as kelvinc says it (#882)
struct meter { x:float64 }
let meter.twice():float64 {
    let y = .x(2)
    return y
}
let main():int32 {
    let m:meter = {1.0}
    println(m.twice())
    return 0
}
// error: 'x' is a field of meter, an f64, not a method: read it, 'self.x'

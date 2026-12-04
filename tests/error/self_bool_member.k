// a method's own .bool, of a struct with no field bool: kelvinc's
// sentence of a converter in kc too (#872)
struct point { x:float64 }
let point.on():bool { return .bool }
let main():int32 {
    let p:point = {1.0}
    println(p.on())
    return 0
}
// error: '.bool' converts a number or reads text, and point is a struct with no field 'bool'

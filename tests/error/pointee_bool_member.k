// pp^.bool of a reference to a let of a struct with no field bool: the
// struct's name, point, not const point, in both, as its has no member
// says it (#874)
struct point { x:float64 }
let main():int32 {
    let p:point = {1.0}
    let pp := &p
    println(pp^.bool)
    return 0
}
// error: '.bool' converts a number or reads text, and point is a struct with no field 'bool'

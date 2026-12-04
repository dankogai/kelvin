// pu^.f64 of a reference to a let of a union with no field f64: bits,
// not const bits, in both (#874)
union bits { i:int32; f:float32 }
let main():int32 {
    let u:bits = {.i = 1}
    let pu := &u
    println(pu^.f64)
    return 0
}
// error: '.f64' converts a number or reads text, and bits is a union with no field 'f64'

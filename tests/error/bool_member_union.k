// u.bool of a union with no field bool: kelvinc's sentence of a
// converter in kc too, as of a struct (#872, #873)
union bits { i:int32; f:float32 }
let main():int32 {
    let u:bits = {.i = 1}
    println(u.bool)
    return 0
}
// error: '.bool' converts a number or reads text, and bits is a union with no field 'bool'

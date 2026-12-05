// a name declared nowhere in a function defined inside a function (#890),
// beside its parameter and a global written after it: Kelvin's error at
// the name
let main():int32 {
    let scaled(v:f64):f64 { return v * factor + offset }
    println(scaled(2.0))
    return 0
}
var factor:f64 = 3.0
// error: 'offset' is declared nowhere

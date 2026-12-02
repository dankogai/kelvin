// a converter of a number called is its attribute's sentence (#850):
// x.f64 of an f128 is an attribute, and x.f64() said '.f64' takes no
// arguments
let main():int32 {
    let x:f128 = 2
    println(x.f64())
    return 0
}
// error: 'f64' is an attribute of f128: read it as '.f64', with no parentheses

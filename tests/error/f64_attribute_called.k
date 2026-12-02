// an f64's attribute called with parentheses is its sentence in both
// compilers (#850), where kelvinc said f64 has no member 'sign'
let main():int32 {
    let x:f64 = -2.5
    println(x.sign())
    return 0
}
// error: 'sign' is an attribute of f64: read it as '.sign', with no parentheses

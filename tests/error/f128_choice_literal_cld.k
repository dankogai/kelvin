// a choice of a literal and a clongdouble, the literal first, where a
// function's f128 goes: kelvinc's sentence in kc too, where kc said
// this is a number (#893)
let h(x:f128):f128 { x }
let main():int32 {
    let q:clongdouble = 2
    let c = true
    println(h(c ? 1.0 : q))
    return 0
}
// error: h takes f128 here, and this is clongdouble: C's function of the name is not called where a Kelvin function has it (#223); declare C's beside it, as in 'let h(x:f64):f64'

// a choice of a clongdouble and a literal where an f128 goes: a number,
// a choice kelvinc types not, in kc as in kelvinc (#881)
let main():int32 {
    let q:clongdouble = 2
    let c = true
    let x:f128 = c ? q : 1.0
    println(x)
    return 0
}
// error: 'x' is an f128, and this is a number

// error: 'v' of 'twice' is an f128, and this is a clongdouble: the two do not mix, C's long double being of the platform's size; convert it, as in 'f128(q)'
// a clongdouble given to a function whose one overload takes an f128 (#847): kelvinc's sentence in kc too, where
// kc said C's function of the name
let twice(v:f128):f128 { return v * 2 }

let main():i32 {
    let q:clongdouble = 1.5
    println(twice(q))
    return 0
}

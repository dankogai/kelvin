// a global cstr given a number by '=': the sentence of '=' and ':=' first,
// as a local's, in kc as in kelvinc, where kc said this is a number (#895)
let gx:cstr = 1.5
let main():int32 {
    println(gx)
    return 0
}
// error: 'gx' is a reference (cstr): assign it with ':=', not '='

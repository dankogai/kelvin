// let s = "a" and a C cast after it: the let's error first, where kelvinc
// reads it, in kc as in kelvinc, where kc said the cast's (#895)
let main():int32 {
    let s = "a"
    let x := (char *)s
    println(x)
    return 0
}
// error: 's' is a reference (cstr): assign it with ':=', not '='

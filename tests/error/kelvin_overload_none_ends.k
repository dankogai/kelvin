// Kelvin.abs of what none of the prelude's overloads fits, beside the
// program's own abs: the sentence ends at the overloads, C having no
// function of the name, in kc as in kelvinc (#881)
let abs(s:cstr):i64 { 0 }
let main():int32 {
    let n = Kelvin.abs("a")
    println(n)
    return 0
}
// error: Kelvin.abs(...) fits none of its 8 overloads

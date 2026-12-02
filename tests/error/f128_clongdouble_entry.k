// error: an entry of Dictionary<String, f128> is an f128, and this is a clongdouble: the two do not mix, C's long double being of the platform's size; convert it, as in 'f128(q)'
// a clongdouble where a Dictionary's f128 value goes (#847): the whole sentence in kc too
let main():i32 {
    let q:clongdouble = 1.5
    var d = Dictionary<String, f128>()
    d["a"] = q
    println(d)
    return 0
}

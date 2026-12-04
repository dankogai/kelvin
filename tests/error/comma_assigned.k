// (a, b) = (b, a): what C's comma gives is a value, in kc as in kelvinc,
// where kc wrote nothing of the line (#877)
let main():int32 {
    var a = 1
    var b = 2
    (a, b) = (b, a)
    println(a, b)
    return 0
}
// error: what ',' gives is a value, and no place to set: '=' sets a variable, a member, an element or 'p^'

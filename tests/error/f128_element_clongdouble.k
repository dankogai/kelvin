// a clongdouble set to an element of a fixed array of f128s: the two do
// not mix, in kc as in kelvinc, where it was C's error (#881)
let main():int32 {
    let q:clongdouble = 2
    var a:[f128] = [1.0, 2.0]
    let i = 1
    a[i] = q
    println(a[1])
    return 0
}
// error: an element is an f128, and this is a clongdouble: the two do not mix

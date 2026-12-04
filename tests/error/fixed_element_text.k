// a[i] = v of a fixed array where v is no element: Kelvin's sentence in
// kc as in kelvinc, where it was C's error (#881)
let main():int32 {
    var a:[f64] = [1.0, 2.0]
    let i = 0
    a[i] = "x"
    println(a[0])
    return 0
}
// error: an element is an f64, and this is text

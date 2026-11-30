// a [const T](N)^ reads its elements alone, and borrows a let's array;
// an array of arrays read is a pointer to its first row (#798): kc
// refused both, the second as a let's, which it is not
let main():int32 {
    let v:[float64](2) = [1.5, 2.5]
    let r:[const float64](2)^ := &v
    var m:[[float64](2)](3)
    m[0][1] = 4.5
    let q:[float64](2)^ := m
    var w:[float64](2)
    w[0] = 6.5
    var p:[float64](2)^ := nowhere
    p := &w
    println(r^[1], " ", q^[1], " ", p^[0])
    return 0
}
// out: 2.5 4.5 6.5

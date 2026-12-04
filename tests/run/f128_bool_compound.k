// x += b of an f128 and a bool takes the bool as 1 or 0, as an f64's
// x += b does (#885), where two of f128's operators fitted it equally;
// x + b is refused as before
let main():i32 {
    var x:f128 = 1.5
    let t = true
    let f = false
    x += t
    println(x)
    x -= f
    x *= t
    println(x)
    x += 3 > 2
    println(x)
    var a:[f128] = [f128(1)]
    a[0] += true
    println(a[0])
    var y:f128 = 1.0
    y /= f
    println(y)
    return 0
}
// out: 2.5
// out: 2.5
// out: 3.5
// out: 2.0
// out: inf

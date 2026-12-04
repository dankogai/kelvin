// a fixed array of no written count whose elements are braces,
// [{1.0}] of a [P]: its count is its elements', in kc as in kelvinc,
// where kc counted none, [P](0), and read past it (#875)
struct point { x:float64 }
let origin():point { let p:point = {0.0}; return p }
let row:[point] = [{4.0}, {5.0}]
let main():int32 {
    let a:[point] = [{1.0}, {2.0}, {3.0}]
    var b:[point] = [{.x = 6.0}, origin()]
    let c:[const point] = [{7.0}]
    var sum = 0.0
    for p in a { sum += p.x }
    let i = 2
    println(a.count, " ", a[i].x, " ", sum)
    println(b.count, " ", b[0].x, " ", b[1].x)
    println(row.count, " ", row[1].x, " ", c[0].x)
    return 0
}
// out: 3 3.0 6.0
// out: 2 6.0 0.0
// out: 2 5.0 7.0

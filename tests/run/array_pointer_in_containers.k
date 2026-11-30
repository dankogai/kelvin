// a pointer to an array, [T](N)^, as an Array's element, a Dictionary's
// value and an Optional's case (#803): kelvinc wrote its declarator
// where one type name goes, C's error; and rows of a count C computes
// declared with zeros, which were = {0}, C's error too
let main():int32 {
    var w:[int64](2)
    w[1] = 7
    var a:Array<[int64](2)^> = $[&w]
    var d:${String: [int64](2)^} = ${"k": &w}
    var o:[int64](2)^? = &w
    var e:[int64](2)^? = none
    let n:int64 = 3
    var g:[[int64](n)](2) = [[int64](n)](2)
    g[1][2] = 5
    println(a.count, " ", a[0]^[1], " ", d.count, " ", o!^[1], " ", e.is(none), " ", g[1][2], " ", g[0][0])
    return 0
}
// out: 1 7 1 7 true 5 0

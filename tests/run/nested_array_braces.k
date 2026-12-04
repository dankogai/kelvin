// a fixed array of fixed arrays of braces, [[{1.0}], [{2.0}]] of a
// [[point]], and one of a struct holding a struct, [{{1.0}, 1}]: each
// counted, read by an index no constant and printed whole, in kc as in
// kelvinc (#875, #876)
struct point { x:float64 }
struct tagged { p:point; n:int32 }
let main():int32 {
    let a:[[point]] = [[{1.0}], [{2.0}]]
    let t:[tagged] = [{{3.0}, 1}, {.p = {4.0}, .n = 2}]
    var i = 1
    println(a.count, " ", a[i][0].x, " ", t.count, " ", t[i].p.x)
    println(t[0].n + t[i].n, " ", a)
    return 0
}
// out: 2 2.0 2 4.0
// out: 3 [[{x: 1.0}], [{x: 2.0}]]

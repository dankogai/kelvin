// a choice of number literals where an f128 goes, c ? 3 : 4.5: each arm
// read as an f128, in kelvinc as in kc; and a choice of two attributes
// of one number type, c ? i64.max : i64.min, typed as an i64 (#877)
struct holder { v:float128 }
let pick(c:bool):float128 { return c ? 1 : 0.5 }
let main():int32 {
    let c = false
    let x:float128 = c ? 3 : 4.5
    var h:holder = {1}
    h.v = c ? 2 : 0.25
    let a:[float128] = [c ? 1 : 0.1]
    println(x, " ", h.v, " ", pick(c), " ", a[0])
    let top = c ? int64.max : int64.min
    println(top, " ", top.typename)
    return 0
}
// out: 4.5 0.25 0.5 0.100000000000000000000000000000000005
// out: -9223372036854775808 i64

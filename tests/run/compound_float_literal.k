// n += 1.5 of an integer n is C's n = n + 1.5, cut to the integer, as
// n = n + 1.5 and n += x of an f64 x are, in kc as in kelvinc, where kc
// said 1.5 has a fraction; n = 1.5 stays refused (#893)
let main():int32 {
    var n:int64 = 1
    n += 1.5
    var m:int32 = 4
    m /= 1.5
    var u:uint128 = 1
    u *= 2.5
    println(n, " ", m, " ", u)
    return 0
}
// out: 2 2 2

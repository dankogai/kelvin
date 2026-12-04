// String(x) of an i128 and a u128: the decimal text, as of an i64,
// where C's error came of both (#886)
let main():int32 {
    let a:i128 = -12
    let b:u128 = u128.max
    let c:i128 = i128.min
    let s:String = String(a)
    println(s, " ", s.count)
    println(String(b))
    println(String(c))
    println(String(i128(5)) + "!")
    return 0
}
// out: -12 3
// out: 340282366920938463463374607431768211455
// out: -170141183460469231731687303715884105728
// out: 5!

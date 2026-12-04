// -x, +x and ~x of a number whose type C's promotion keeps are of that
// type where no type is written, in kelvinc as in kc: -f64.infinity, -d
// of an f64, ~n of an i64, -u of a u32 (#877)
let main():int32 {
    var low = -f64.infinity
    let d = 2.5
    let neg = -d
    let n:int64 = 6
    let flipped = ~n
    let u:uint32 = 2
    let wrapped = -u
    let f:float32 = 1.5
    let g = +f
    println(low, " ", neg, " ", flipped, " ", wrapped)
    println(g.typename, " ", flipped.typename, " ", (-i64.max).typename)
    low = 0.0
    println(low)
    return 0
}
// out: -inf -2.5 -7 4294967294
// out: f32 i64 i64
// out: 0.0

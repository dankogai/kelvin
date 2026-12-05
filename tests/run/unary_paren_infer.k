// -(-n), ~(~n), -(d * 2) and -(1 + 2), a unary of a unary or of
// arithmetic in parentheses, are of the type C's arithmetic gives it
// where no type is written, in kelvinc as in kc, where kelvinc said
// 'y' needs a type; of an i8, C's int (#893)
let main():int32 {
    let n:int64 = 5
    let d = 1.5
    let s:int8 = 3
    let a = -(-n)
    let b = ~(~n)
    let c = -(d * 2)
    let e = -(1 + 2)
    let f = -(-s)
    println(a, " ", b, " ", c, " ", e, " ", f)
    println(a.typename, " ", c.typename, " ", e.typename, " ", f.typename)
    return 0
}
// out: 5 5 -3.0 -3 3
// out: i64 f64 i64 i32

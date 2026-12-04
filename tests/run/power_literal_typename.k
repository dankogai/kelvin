// a power of two integer literals is worked out to the literal it is,
// whose .typename is C's, as 42's is: 2 ** 10 an i32 in kc as in
// kelvinc, 2 ** 40 an i64; a let of one is an i64, as a literal's (#884)
let main():int32 {
    let x = 2 ** 10
    println((2 ** 10).typename, " ", (2 ** 40).typename, " ", ((-2) ** 3).typename, " ", x.typename)
    return 0
}
// out: i32 i64 i32 i64

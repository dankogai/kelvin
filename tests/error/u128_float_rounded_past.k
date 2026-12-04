// a float literal whose digits fit a u128 but whose double, 2^128, does
// not: refused as a literal past the range is, where each compiler built
// it and printed another number (#888)
let main():int32 {
    let x:u128 = 340282366920938463463374607431768211455.0
    println(x)
    return 0
}
// error: 340282366920938463463374607431768211455.0 does not fit u128, whose values are 0 to 340282366920938463463374607431768211455

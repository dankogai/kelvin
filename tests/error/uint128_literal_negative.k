// -1 where a u128 goes is past its range, as a u64's (#887)
let main():int32 {
    let y:u128 = -1
    println(y)
    return 0
}
// error: -1 does not fit u128, whose values are 0 to 340282366920938463463374607431768211455

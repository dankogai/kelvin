// x & 1 of an f32, and so of |, ~, << and >>: Kelvin's words at the
// operator, where C's error came (#882)
let main():int32 {
    let x:float32 = 2.5
    println(x & 1)
    return 0
}
// error: '&' is of integers, and this is an f32

// .oct of an f128 is a property of integers, in kc too (#854), where kc
// said f128 has no member 'oct'
let main():int32 {
    let x:f128 = 1
    println(x.oct)
    return 0
}
// error: '.oct' is a property of integers

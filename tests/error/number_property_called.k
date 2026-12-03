// a number's property called with parentheses is the attribute's
// sentence in both compilers (#853), where each said f64 has no member
// 'hex', which it has
let main():int32 {
    let x:f64 = 1.5
    println(x.hex())
    return 0
}
// error: 'hex' is an attribute of f64: read it as '.hex', with no parentheses

// error: 'oct' is an attribute of u8: read it as '.oct', with no parentheses
// an integer's .oct called, of an element (#853)
let main():int32 {
    let a:[u8] = [8, 9]
    println(a[0].oct())
    return 0
}

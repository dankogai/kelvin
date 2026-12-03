// an f128's .cstr called, the attribute's sentence (#853), where kelvinc
// said f128 has no member 'cstr': its fields are lo and hi, and kc this
// method is not known
let main():int32 {
    let x:f128 = 1.5
    println(x.cstr())
    return 0
}
// error: 'cstr' is an attribute of f128: read it as '.cstr', with no parentheses

// c.oct() of C's enum, an attribute it has called: the attribute's
// sentence, as a number's (#853), where both said it had no member (#886)
enum color { red, green, blue }
let main():int32 {
    let c = green
    println(c.oct())
    return 0
}
// error: 'oct' is an attribute of color: read it as '.oct', with no parentheses

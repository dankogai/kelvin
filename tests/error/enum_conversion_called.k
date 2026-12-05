// c.i64() of C's enum, a conversion called: the attribute's sentence,
// as c.oct() and an i32's n.i64() say it, where both said to read text
// in a base, and c.i64 works (#896)
enum color { red, green }
let main():int32 {
    let c:color = green
    println(c.i64())
    return 0
}
// error: 'i64' is an attribute of color: read it as '.i64', with no parentheses

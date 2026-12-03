// an enum's member it has not, read, in kc too (#854)
enum color { red, green }
let main():int32 {
    let c:color = color.green
    println(c.name)
    return 0
}
// error: enum color has no member 'name'

// an i64? where a plain enum goes: its name in Kelvin's spelling, color,
// in kelvinc as in kc, where kelvinc said enum color (#900)
enum color { red, green }
let main():int32 {
    let x:i64? = 1
    var c:color = x
    println(c)
    return 0
}
// error: this is i64?, an Optional, where color goes: unwrap it with '!', or give a default with '??'

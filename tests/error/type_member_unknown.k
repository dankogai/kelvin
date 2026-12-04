// color.nosuch, a member no value of the C enum has, read of the type's
// own name: at the type's name, where C's error came (#887)
enum color { red, green }
let main():int32 {
    let n:i64 = color.nosuch
    println(n)
    return 0
}
// error: 'color' is a type, and has no member 'nosuch'

// color.green, C's enum's value written with its type's name: its
// enumerators are bare, in Kelvin's words, where C's error came (#886)
enum color { red, green, blue }
let main():int32 {
    let c:color = color.green
    println(c)
    return 0
}
// error: 'color.green' names nothing: a C enum's values are bare, so write 'green'

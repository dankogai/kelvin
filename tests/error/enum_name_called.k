// a C enum's name called, as a conversion of a number, is refused in
// Kelvin's words in both compilers, where it was C's error (#859)
enum color { red, green, blue }
let show(c:color) { println(c) }
let main():int32 {
    show(color(1))
    return 0
}
// error: 'color' is an enum, not a function: a value of it is an enumerator, 'red', or 'v as color'

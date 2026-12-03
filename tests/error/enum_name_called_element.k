// a C enum's name called as an element of a fixed array of the enum:
// kelvinc's sentence in kc too, where kc said the element is not one
// (#860 found, #861)
enum color { red, green, blue }
let main():int32 {
    let cs:[color] = [red, color(1)]
    println(cs[1])
    return 0
}
// error: 'color' is an enum, not a function: a value of it is an enumerator, 'red', or 'v as color'

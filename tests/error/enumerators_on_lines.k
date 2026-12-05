// a C enum's enumerators on lines of their own with no ',' between:
// kelvinc's expected '}' at the second in kc too, where kc built it, its
// enumerators separated by ',' alone since #880 (#892)
enum color {
    red
    green
}
let main():int32 {
    println(green as int64)
    return 0
}
// error: expected '}', found 'green'

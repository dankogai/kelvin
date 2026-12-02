// error: '.f64' takes no arguments: read text in a base with f64(text, base)
// a converter of text called with no arguments, kelvinc's sentence in kc
// too (#850), where kc said this method is not known
let main():int32 {
    println("1.5".f64())
    return 0
}

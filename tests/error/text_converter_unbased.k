// error: '.f64' takes no arguments: read it as '.f64', with no parentheses
// a converter of text called with no arguments, kelvinc's sentence in kc
// too (#850), where kc said this method is not known; a float's is its
// attribute's, '.f64', a float being read with no base (#886)
let main():int32 {
    println("1.5".f64())
    return 0
}

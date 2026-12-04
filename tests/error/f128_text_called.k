// "1".f128(), an f128 of text called: the sentence of "1".f64() in
// both, where C's error and kc's this method is not known came (#886)
let main():int32 {
    println("1".f128())
    return 0
}
// error: '.f128' takes no arguments: read it as '.f128', with no parentheses

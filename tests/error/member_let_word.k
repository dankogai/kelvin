// a member written with let, as a variable is: kelvinc's expected a
// name in kc too, where kc said a member says its type (#880)
struct P { let x:f128 }
let main():int32 {
    println(1)
    return 0
}
// error: expected a name, found 'let'

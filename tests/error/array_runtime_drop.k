// .drop, .state and .job are the runtime's C fields in kc too, as
// kelvinc says them of any built-in type, where kc said an Array has no
// member 'drop' (#862)
let main():int32 {
    let xs = $[1, 2, 3]
    println(xs.drop)
    return 0
}
// error: '.drop' is the runtime's C field of an Array, no member of Kelvin's

// a member read through a pointer to a plain enum: it has none, in kc as
// in kelvinc, where kc said the pointer's sentence of a struct (#888)
enum color { red, green }
let main():int32 {
    var c:color = red
    var r:color^ := &c
    println(r.nosuch)
    return 0
}
// error: color^ has no member 'nosuch'

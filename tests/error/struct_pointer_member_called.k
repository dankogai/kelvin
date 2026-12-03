// a pointer's member called, where its struct has none of the name,
// says the member is read through the pointer, in kc too (#854)
struct point { x: float64; y: float64 }
let main():int32 {
    var p:point = {1.0, 2.0}
    let r := &p
    println(r.radius())
    return 0
}
// error: '.radius' of struct point^, a pointer: its member is 'r^.radius'

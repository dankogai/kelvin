// overloads no argument fits, of a let's borrow: the struct by its
// name, box, in kelvinc as in kc, where kelvinc said const box (#884)
struct box { v:float64 }
let box.add(x:int32):float64 { return .v }
let box.add(x:float32):float64 { return .v }
let main():int32 {
    let b:box = {1.0}
    let bp := &b
    println(bp^.add("x"))
    return 0
}
// error: '.add' of box takes no such arguments: it has 2 overloads, and these fit none

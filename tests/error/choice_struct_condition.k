// a choice whose condition is a struct, a let's value: the condition's
// sentence in kc too, before the let's type, where kc said 'x' needs a
// type (#884)
struct box { v:float64 }
let main():int32 {
    let b:box = {1.0}
    let x = b ? 1 : 2
    return 0
}
// error: a condition must be a bool, not box

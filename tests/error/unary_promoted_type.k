// -x of an i8, which C promotes to an int: no type is inferred, in kc as
// in kelvinc, where kc inferred one; -x of an i32 and wider is (#877)
let main():int32 {
    let x:int8 = 1
    let y = -x
    println(y)
    return 0
}
// error: 'y' needs a type: write 'y:T = ...' (or 'y:T := ...' for a reference); Kelvin infers a type from literals, bools, values written 'v:T', 'v as T' or 'T(v)', anonymous functions that write their parameters, and values whose type it sees, not from arithmetic or what only C sees

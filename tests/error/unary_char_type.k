// -(-'a') and -('a' + 1): a unary of arithmetic of a character infers no
// type, as 'a' + 1 does not, in kc as in kelvinc (#897), where kc
// inferred an i64
let main():int32 {
    let y = -('a' + 1)
    println(y)
    return 0
}
// error: 'y' needs a type: write 'y:T = ...' (or 'y:T := ...' for a reference); Kelvin infers a type from literals, bools, values written 'v:T', 'v as T' or 'T(v)', anonymous functions that write their parameters, and values whose type it sees, not from arithmetic or what only C sees

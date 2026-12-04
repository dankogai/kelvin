// b.flip(2) of a bool as a declaration's value: the sentence of .flip()
// first in kc as in kelvinc, where kc said 'q' needs a type (#881)
let main():int32 {
    let b = true
    let q = b.flip(2)
    println(q)
    return 0
}
// error: '.flip()' of a bool takes nothing: it is b = !b

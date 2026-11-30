// braces where a function of no parameter is declared are its body
// (#801), as kelvinc reads them by the type: kc read a list, this is no
// function, where () goes
let main():int32 {
    let t:() := { println("t") }
    t()
    var u:():int64 := { 5 }
    println(u())
    let w:():int64 := {
        println("w")
        return 7
    }
    println(w())
    return 0
}
// out: t
// out: 5
// out: w
// out: 7

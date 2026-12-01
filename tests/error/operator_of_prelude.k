// an operator of the prelude's own types is the prelude's (#606): a
// program's of the same types met it at link, a duplicate symbol, and no
// Kelvin. says which of two is meant, as Kelvin.name does of a function
let +(a:cf64, b:cf64):cf64 { a }
let main():int32 {
    println(cf64(1.0, 2.0) + cf64(1.0, 1.0))
    return 0
}
// error: operator + of (cf64, cf64) is the prelude's, and a program defines no other of the same types (#606)

// sizeof(Late.nosuch) of a struct written after main: kelvinc's sentence
// at the name in kc, as of one written before, where kc said expected ')'
// at the '.', or of one before has no type 'nosuch' defined in it (#902)
let main():int32 {
    println(sizeof(Late.nosuch))
    return 0
}
struct Late { x:float64 }
// error: 'Late' is a type, and has no member 'nosuch'

// extern var g with no type, extern let g too: the variable's sentence
// at the name in kelvinc as in kc, as of var g with no type and no value
// (#899), where kelvinc said expected ':' at the next line (#902)
extern var g
let main():int32 {
    return 0
}
// error: a variable without a type has a value to infer it from: write name:T

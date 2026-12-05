// sizeof(size_t) of a type of the C headers the prelude includes, with no
// header imported, is the type's size, as 'let q:size_t' and (size_t){1}
// take the type, where both said 'size_t' is declared nowhere (#894)
let main():int32 {
    println(sizeof(size_t), " ", sizeof(int32_t), " ", sizeof(uint8_t), " ", sizeof(div_t))
    return 0
}
// out: 8 4 1 8

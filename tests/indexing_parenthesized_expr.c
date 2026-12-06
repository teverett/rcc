// EXPECT: 42
// Regression: indexing a parenthesized expression ('((uint8_t *)addr)[i]') used to fail to
// parse at all - grammar/c/CParser.g4's indexExpr alternative only accepted a bare IDENT as the
// thing being indexed. Added indexPtrExpr ('(' expr ')' ('[' idx+=expr ']')+), desugared in
// BuildAst.cpp to real C's own '*(base+i)' (there's no declared array shape to combine
// multiple subscripts against for a computed pointer, unlike a real multi-dimensional array's
// own indexExpr), and the matching assignIndexPtrExpr for writing through it the same way.
unsigned char buf[4];

int main() {
    unsigned int base = (unsigned int)&buf;
    ((unsigned char *)base)[2] = 42;
    return ((unsigned char *)base)[2];
}

// EXPECT: 99
// Regression: a parenthesized dereference couldn't be an assignment target.
// '(*(uint8_t *)addr) = val;' used to fail to parse - grammar/c/CParser.g4's assignment-
// statement alternatives only recognized a bare '*condExpr' left-hand side (assignDerefExpr),
// never one wrapped in its own outer parens, even though the exact same expression with no
// outer parens, and reading through the parenthesized form, both already worked. Added
// assignParenDerefExpr ('(' '*' ptr=condExpr ')' op=assignOp val=expr), building the identical
// DerefAssign/CompoundDerefAssign node the unparenthesized form already does.
unsigned char cell;

int main() {
    unsigned int addr = (unsigned int)&cell;
    (*(unsigned char *)addr) = 99;
    return *(unsigned char *)addr;
}

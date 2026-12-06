// EXPECT: 3
// Regression: IRBuilder::registerStructs() used to resolve every member's struct/union type via
// resolveStructType(), which requires the tag to already have a complete layout registered -
// fine for a by-value nested member (whose own offset genuinely depends on the pointee's real
// size), but wrong for a pointer member, since a pointer is always one native int wide regardless
// of its pointee (see widthOf()'s own comment) and so doesn't need the pointee's layout known
// yet. That made a struct naming itself through a pointer field - `struct mount *parent` inside
// `struct mount`, standard, legal C - fail to compile at all ("'struct mount' is used before
// it's defined"), even though nothing about this member needs the struct's own size.
struct mount {
    int id;
    struct mount *parent;
};

int main() {
    struct mount root;
    struct mount child;
    root.id = 1;
    root.parent = 0;
    child.id = 2;
    child.parent = &root;
    return child.parent->id + child.id;
}

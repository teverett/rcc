// EXPECT: 43
// A global (here file-scope 'static') array of struct - previously
// rejected outright by IRBuilder.cpp, and even without that rejection
// would have miscompiled on every backend (each one's own zero-fill
// logic for a global struct/union ran only for a *single* aggregate,
// never an array of them - see each codegen's own `generate()`, fixed
// alongside this test).
struct dev_node {
    int id;
    int state;
};

#define DEV_MAX_NODES 4
static struct dev_node nodes[DEV_MAX_NODES];

int main() {
    int i;
    for (i = 0; i < DEV_MAX_NODES; i = i + 1) {
        nodes[i].id = i;
        nodes[i].state = i * 10;
    }
    // 0 + 10 + 3 + 30 = 43
    return nodes[0].id + nodes[1].state + nodes[3].id + nodes[3].state;
}

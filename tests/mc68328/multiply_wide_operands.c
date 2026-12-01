// EXPECT: 31
// 32-bit `*`, `*=` and array-of-struct index scaling with operands wider than 16 bits (the
// MC68328's 68EC000 core only multiplies 16x16 in hardware): each check that holds sets one bit.
struct Rec { char k; short v; char pad; long w; char t; };
long scale(long x) { return x * 50000; }
int main() {
    long big = 123456;
    unsigned long mask = 0x00FF00FFUL;
    int i = 2;
    int ok = 0;
    struct Rec recs[3];
    if (scale(3) == 150000) ok += 1;
    if (big * -1000 == -123456000) ok += 2;
    if (mask * 0x101UL == 0xFFFFFFFFUL) ok += 4;
    big *= big;
    if (big == -1938485248) ok += 8;
    recs[i].w = 77777;
    recs[i].t = 9;
    if (recs[2].w + recs[2].t == 77786) ok += 16;
    return ok;
}

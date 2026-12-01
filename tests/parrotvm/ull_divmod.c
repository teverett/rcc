// EXPECT: 1
// unsigned long long division and remainder treat the top bit as magnitude, not sign.
unsigned long long idu(unsigned long long v) { return v; }

int main() {
    unsigned long long m = idu(0xFFFFFFFFFFFFFFFFULL);
    unsigned long long h = idu(0x8000000000000000ULL);
    if (m / 10ULL != 1844674407370955161ULL) return 0;
    if (m % 10ULL != 5ULL) return 0;
    if (h / 2ULL != 0x4000000000000000ULL) return 0;
    if (h % 3ULL != 2ULL) return 0;
    if (m / h != 1ULL) return 0;
    return 1;
}

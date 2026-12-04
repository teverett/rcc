// EXPECT: 1
//
// Every C integer width at its limits: loads sign- or zero-extend through MOVXBD/MOVZBD/
// MOVXWD/MOVZWD, stores truncate through MOVB/MOVW, and arithmetic wraps at each width.
signed char sc;
unsigned char uc;
short ss;
unsigned short us;
int si;
unsigned int ui;
long long sll;
unsigned long long ull;

int main() {
    sc = 127;
    sc = sc + 1;
    if (sc != -128) return 0;
    uc = 255;
    uc = uc + 1;
    if (uc != 0) return 0;
    uc = 200;
    if (uc + 100 != 300) return 0;  // promoted to int before the add
    ss = 32767;
    ss = ss + 1;
    if (ss != -32768) return 0;
    us = 65535;
    us = us + 2;
    if (us != 1) return 0;
    si = 2147483647;
    si = si + 1;
    if (si != -2147483647 - 1) return 0;
    ui = 4294967295U;
    ui = ui + 1U;
    if (ui != 0U) return 0;
    sc = -1;
    if ((unsigned char)sc != 255) return 0;
    if ((int)sc != -1) return 0;
    ss = -2;
    if ((unsigned short)ss != 65534) return 0;
    ui = 3000000000U;
    if ((int)ui >= 0) return 0;
    sll = 9223372036854775807LL;
    sll = sll + 1LL;
    if (sll >= 0LL) return 0;
    ull = 0ULL;
    ull = ull - 1ULL;
    if (ull != 18446744073709551615ULL) return 0;
    sll = -5;  // int to long long sign-extends
    if (sll != -5LL) return 0;
    ull = 4000000000U;  // unsigned int to long long zero-extends
    if (ull != 4000000000ULL) return 0;
    if ((int)(sll * 3LL) != -15) return 0;
    if ((short)70000 != 4464) return 0;
    if ((signed char)300 != 44) return 0;
    return 1;
}

#include "ipx.h"

void ipx_halt() {
    asm {
    halt:
        ba halt
        nop
    }
}

char *ipx_memset(char *dst, int c, int n) {
    int i;
    i = 0;
    while (i < n) {
        dst[i] = c;
        i = i + 1;
    }
    return dst;
}

char *ipx_memcpy(char *dst, char *src, int n) {
    int i;
    i = 0;
    while (i < n) {
        dst[i] = src[i];
        i = i + 1;
    }
    return dst;
}

char *ipx_memmove(char *dst, char *src, int n) {
    int i;
    if (dst == src || n <= 0) {
        return dst;
    }
    if (dst < src) {
        i = 0;
        while (i < n) {
            dst[i] = src[i];
            i = i + 1;
        }
    } else {
        i = n - 1;
        while (i >= 0) {
            dst[i] = src[i];
            i = i - 1;
        }
    }
    return dst;
}

int ipx_memcmp(char *a, char *b, int n) {
    int i;
    unsigned char ca;
    unsigned char cb;
    i = 0;
    while (i < n) {
        ca = a[i];
        cb = b[i];
        if (ca != cb) {
            return ca - cb;
        }
        i = i + 1;
    }
    return 0;
}

int ipx_strlen(char *s) {
    int i;
    i = 0;
    while (s[i] != 0) {
        i = i + 1;
    }
    return i;
}

char *ipx_strcpy(char *dst, char *src) {
    int i;
    i = 0;
    while (src[i] != 0) {
        dst[i] = src[i];
        i = i + 1;
    }
    dst[i] = 0;
    return dst;
}

char *ipx_strncpy(char *dst, char *src, int n) {
    int i;
    i = 0;
    while (i < n && src[i] != 0) {
        dst[i] = src[i];
        i = i + 1;
    }
    while (i < n) {
        dst[i] = 0;
        i = i + 1;
    }
    return dst;
}

int ipx_strcmp(char *a, char *b) {
    int i;
    unsigned char ca;
    unsigned char cb;
    i = 0;
    while (1) {
        ca = a[i];
        cb = b[i];
        if (ca != cb) {
            return ca - cb;
        }
        if (ca == 0) {
            return 0;
        }
        i = i + 1;
    }
}

int ipx_strncmp(char *a, char *b, int n) {
    int i;
    unsigned char ca;
    unsigned char cb;
    i = 0;
    while (i < n) {
        ca = a[i];
        cb = b[i];
        if (ca != cb) {
            return ca - cb;
        }
        if (ca == 0) {
            return 0;
        }
        i = i + 1;
    }
    return 0;
}

int ipx_abs(int x) {
    if (x < 0) {
        return -x;
    }
    return x;
}

int ipx_utoa(unsigned int value, char *buf) {
    char tmp[11];
    int i;
    int len;
    int j;
    i = 0;
    if (value == 0) {
        buf[0] = '0';
        buf[1] = 0;
        return 1;
    }
    while (value > 0) {
        tmp[i] = (value % 10) + '0';
        value = value / 10;
        i = i + 1;
    }
    len = i;
    j = 0;
    while (j < len) {
        buf[j] = tmp[len - 1 - j];
        j = j + 1;
    }
    buf[len] = 0;
    return len;
}

int ipx_itoa(int value, char *buf) {
    unsigned int u;
    int len;
    if (value < 0) {
        buf[0] = '-';
        u = -value;
        len = ipx_utoa(u, buf + 1) + 1;
        return len;
    }
    return ipx_utoa(value, buf);
}

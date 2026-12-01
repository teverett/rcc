long long total;
long long combine(long long hi, int lo, long long bias) {
    long long t = hi + lo + bias;
    if (total == 0) total = t;
    return t;
}

int helper_in_main(int v);

int scale(int v) { return helper_in_main(v * 10) + 10; }

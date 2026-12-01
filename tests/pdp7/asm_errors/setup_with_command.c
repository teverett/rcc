// lacq uses bits only the setup command decodes.
// EXPECT_ERROR: works only with the EAE setup command
// EXPECT_ERROR_LINE: 7
int main() {
#if defined(__PDP7__)
    asm {
        lacq lrs 1
    }
#endif
    return 0;
}

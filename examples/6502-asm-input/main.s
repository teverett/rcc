org 1536

ptr = 0
ac = 2
bc = 4
cx = 6
dx = 8
fp = 10
sp = 12
aBase = 14
wac = 16
wbc = 24
wtmp = 32
wtmp2 = 40

_start:
    ldai 0
    sta sp
    ldai 2
    sta sp+1
    jsr fn_main
    lda ac
halt:
    jmp halt

fn_main:
    lda fp
    pha
    lda fp+1
    pha
    lda sp
    sta fp
    lda sp+1
    sta fp+1
    ldai 7
    sta ac
    ldai 0
    sta ac+1
    lda fp
    sta sp
    lda fp+1
    sta sp+1
    pla
    sta fp+1
    pla
    sta fp
    rts
    lda fp
    sta sp
    lda fp+1
    sta sp+1
    pla
    sta fp+1
    pla
    sta fp
    rts


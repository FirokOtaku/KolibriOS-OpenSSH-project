/*
 * Freestanding entry for MENUET01 static binaries (see newlib libc/static.lds).
 * Allocates stack via syscall 68/12, then calls main().
 */
    .text
    .global __start
    .extern main

    .equ KOS_STACK_BYTES, 65536

__start:
    movl    $68, %eax
    movl    $12, %ebx
    movl    $KOS_STACK_BYTES, %ecx
    addl    $4095, %ecx
    andl    $-4096, %ecx
    int     $0x40
    testl   %eax, %eax
    jz      .halt
    addl    %eax, %ecx
    movl    %eax, %fs:8
    movl    %ecx, %fs:12
    movl    %ecx, %esp

    call    main

.halt:
    movl    $-1, %eax
    int     $0x40
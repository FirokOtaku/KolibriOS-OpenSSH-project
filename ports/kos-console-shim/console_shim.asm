; KolibriOS console.obj shim for OpenSSH sessions (P2-2).
; Loaded by libc.obj of every console program from /sys/lib/console.obj.
; If the calling process is the /sys/shell started by sshd (shared memory
; "KOSSSHCON"), console I/O is redirected to the SSH bridge. Otherwise all
; calls are forwarded to the original library saved as /sys/lib/congui.obj.

format PE DLL at 0

SHM_MAGIC       = 0x4B535348
OFF_MAGIC       = 0
OFF_ACTIVE      = 4
OFF_SHELL_PID   = 8
OFF_SHELL_READY = 12
OFF_SHELL_EXIT  = 16
OFF_IN_EOF      = 20
OFF_IN_HEAD     = 24
OFF_IN_COUNT    = 28
OFF_OUT_HEAD    = 32
OFF_OUT_COUNT   = 36
OFF_OWNER_PID   = 40
OFF_CLAIM_PID   = 44
IN_SIZE         = 4096
OUT_SIZE        = 32768
OFF_IN          = 64
OFF_OUT         = 64 + IN_SIZE
section '.flat' code readable executable
include 'export.inc'


; ---------------- helpers ----------------

; eax = current pid
cur_pid:
        push    ebx
        push    ecx
        push    edx
        sub     esp, 1024
        mov     eax, 9
        mov     ebx, esp
        or      ecx, -1
        int     0x40
        mov     eax, [esp+30]
        add     esp, 1024
        pop     edx
        pop     ecx
        pop     ebx
        ret

yield:
        push    eax
        mov     eax, 68
        mov     ebx, 1
        int     0x40
        pop     eax
        ret

delay1:
        push    eax
        push    ebx
        mov     eax, 5
        mov     ebx, 1
        int     0x40
        pop     ebx
        pop     eax
        ret

; load original console library once. preserves regs.
load_orig:
        cmp     dword [orig_tried], 0
        jne     .done
        pushad
        mov     dword [orig_tried], 1
        mov     eax, 68
        mov     ebx, 19
        mov     ecx, orig_path
        int     0x40
        mov     [orig_exp], eax
        test    eax, eax
        jz      .pd
        ; if first export begins with 'lib_', call it
        mov     esi, [eax]
        test    esi, esi
        jz      .pd
        cmp     dword [esi], 'lib_'
        jne     .pd
        mov     esi, [eax+4]
        mov     eax, 68
        mov     ebx, 11
        mov     ecx, mem_alloc
        mov     edx, mem_free
        mov     edi, mem_realloc
        call    esi
.pd:
        popad
.done:
        ret

mem_alloc:
        push    ebx
        mov     eax, 68
        mov     ebx, 12
        int     0x40
        pop     ebx
        ret
mem_free:
        push    ebx
        mov     eax, 68
        mov     ebx, 13
        int     0x40
        pop     ebx
        ret
mem_realloc:
        push    ebx
        mov     eax, 68
        mov     ebx, 20
        int     0x40
        pop     ebx
        ret

; find export. esi = name -> eax = address (0 if none)
find_export:
        push    ebx
        push    ecx
        push    edx
        push    edi
        mov     ebx, [orig_exp]
        test    ebx, ebx
        jz      .none
.next:
        mov     edx, [ebx]
        test    edx, edx
        jz      .none
        mov     edi, esi
.cmp:
        mov     al, [edx]
        mov     cl, [edi]
        cmp     al, cl
        jne     .no
        test    al, al
        jz      .yes
        inc     edx
        inc     edi
        jmp     .cmp
.no:
        add     ebx, 8
        jmp     .next
.yes:
        mov     eax, [ebx+4]
        jmp     .ret
.none:
        xor     eax, eax
.ret:
        pop     edi
        pop     edx
        pop     ecx
        pop     ebx
        ret

; decide mode once per process. out: [mode] 1 bridge, 2 forward
decide:
        cmp     dword [mode], 0
        jne     .done
        pushad
        mov     dword [mode], 2
        mov     eax, 68
        mov     ebx, 22
        mov     ecx, shm_name
        xor     edx, edx        ; size (ignored for existing area)
        mov     esi, 1          ; SHM_OPEN | SHM_WRITE: read-only mapping faults on writes
        int     0x40
        test    eax, eax
        jz      .fin
        cmp     dword [eax+OFF_MAGIC], SHM_MAGIC
        jne     .fin
        cmp     dword [eax+OFF_ACTIVE], 1
        jne     .fin
        mov     [shm], eax
        call    cur_pid
        mov     ebx, [shm]
        ; wait until sshd publishes the PID of the /sys/shell it started
        mov     ecx, 300
.wpid:
        cmp     dword [ebx+OFF_CLAIM_PID], 0
        jne     .gotpid
        push    ecx
        call    delay1
        pop     ecx
        dec     ecx
        jnz     .wpid
        jmp     .fin
.gotpid:
        cmp     [ebx+OFF_CLAIM_PID], eax
        jne     .fin
        mov     dword [mode], 1
        mov     dword [ebx+OFF_SHELL_READY], 1
.fin:
        popad
.done:
        ret

; write al to output ring (bridge)
out_byte:
        push    ebx
        push    ecx
        push    edx
        mov     ebx, [shm]
.wait:
        cmp     dword [ebx+OFF_ACTIVE], 1
        jne     .drop
        mov     ecx, [ebx+OFF_OUT_COUNT]
        cmp     ecx, OUT_SIZE
        jb      .put
        call    delay1
        jmp     .wait
.put:
        mov     edx, [ebx+OFF_OUT_HEAD]
        add     edx, ecx
        cmp     edx, OUT_SIZE
        jb      .nowrap
        sub     edx, OUT_SIZE
.nowrap:
        mov     [ebx+OFF_OUT+edx], al
        inc     ecx
        mov     [ebx+OFF_OUT_COUNT], ecx
.drop:
        pop     edx
        pop     ecx
        pop     ebx
        ret

; esi = ptr, ecx = len
out_buf:
        push    eax
        push    ecx
        push    esi
        test    ecx, ecx
        jz      .d
.l:
        lodsb
        call    out_byte
        loop    .l
.d:
        pop     esi
        pop     ecx
        pop     eax
        ret

; esi asciz
out_asciiz:
        push    eax
        push    esi
.l:
        lodsb
        test    al, al
        jz      .d
        call    out_byte
        jmp     .l
.d:
        pop     esi
        pop     eax
        ret

; read key -> eax (0 if eof). blocks.
in_key:
        push    ebx
        push    ecx
        mov     ebx, [shm]
.wait:
        mov     ecx, [ebx+OFF_IN_COUNT]
        test    ecx, ecx
        jnz     .get
        cmp     dword [ebx+OFF_IN_EOF], 0
        jne     .eof
        cmp     dword [ebx+OFF_ACTIVE], 1
        jne     .eof
        call    delay1
        jmp     .wait
.get:
        mov     eax, [ebx+OFF_IN_HEAD]
        movzx   eax, byte [ebx+OFF_IN+eax]
        push    eax
        mov     eax, [ebx+OFF_IN_HEAD]
        inc     eax
        cmp     eax, IN_SIZE
        jb      .nw
        xor     eax, eax
.nw:
        mov     [ebx+OFF_IN_HEAD], eax
        dec     ecx
        mov     [ebx+OFF_IN_COUNT], ecx
        pop     eax
        ; translate DEL to backspace
        cmp     al, 0x7f
        jne     .r
        mov     al, 8
.r:
        ; put scancode-ish? shell uses low byte only when nonzero
        jmp     .out
.eof:
        xor     eax, eax
.out:
        pop     ecx
        pop     ebx
        ret

; ---------------- exports ----------------

align 4
s_START:
        push    ebx
        mov     eax, 68
        mov     ebx, 11
        int     0x40
        pop     ebx
        or      eax, -1
        ret     4

align 4
s_con_init:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_init
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        ret     20              ; stdcall: 5 args (was plain ret -> stack skewed by 20, crash in libc)
.r:
        ret     20

align 4
s_con_printf:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_printf
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    ebp
        mov     ebp, esp
        pushad
        mov     esi, [ebp+8]
        lea     edi, [ebp+12]
        call    fmt_printf
        popad
        pop     ebp
        xor     eax, eax
.r:
        ret

align 4
s_con_write_asciiz:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_write_asciiz
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    esi
        mov     esi, [esp+8]
        call    out_asciiz
        pop     esi
.r:
        ret     4

align 4
s_con_write_string:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_write_string
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    esi
        push    ecx
        mov     esi, [esp+12]
        mov     ecx, [esp+16]
        call    out_buf
        pop     ecx
        pop     esi
.r:
        ret     8

align 4
s_con_getch2:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_getch2
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        call    in_key
        ret
.r:
        xor     eax, eax
        ret

align 4
s_con_getch:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_getch
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        call    in_key
        and     eax, 0xff
        ret
.r:
        xor     eax, eax
        ret

align 4
s_con_kbhit:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_kbhit
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, [shm]
        mov     eax, [eax+OFF_IN_COUNT]
        ret
.r:
        xor     eax, eax
        ret

; line input for console apps attached via shell protocol
align 4
s_con_gets:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_gets
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    ebx
        push    edi
        mov     edi, [esp+12]
        mov     ebx, [esp+16]
        call    read_line
        pop     edi
        pop     ebx
        mov     eax, [esp+4]
        ret     8
.r:
        xor     eax, eax
        ret     8

align 4
s_con_gets2:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_gets2
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    ebx
        push    edi
        mov     edi, [esp+16]
        mov     ebx, [esp+20]
        call    read_line
        pop     edi
        pop     ebx
        mov     eax, [esp+8]
        ret     12
.r:
        xor     eax, eax
        ret     12

; edi=buf ebx=n
read_line:
        push    eax
        push    ecx
        push    edx
        xor     ecx, ecx
        dec     ebx
.l:
        call    in_key
        test    eax, eax
        jz      .end
        cmp     al, 13
        je      .end
        cmp     al, 10
        je      .end
        cmp     al, 8
        je      .bs
        cmp     ecx, ebx
        jae     .l
        mov     [edi+ecx], al
        inc     ecx
        call    out_byte
        jmp     .l
.bs:
        test    ecx, ecx
        jz      .l
        dec     ecx
        mov     al, 8
        call    out_byte
        mov     al, ' '
        call    out_byte
        mov     al, 8
        call    out_byte
        jmp     .l
.end:
        mov     byte [edi+ecx], 0
        mov     al, 13
        call    out_byte
        mov     al, 10
        call    out_byte
        pop     edx
        pop     ecx
        pop     eax
        ret

align 4
s_con_exit:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_exit
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        cmp     byte [esp+4], 0
        je      .r
        push    eax
        mov     eax, [shm]
        mov     dword [eax+OFF_SHELL_EXIT], 1
        pop     eax
.r:
        ret     4

align 4
s_con_cls:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_cls
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    esi
        mov     esi, ansi_cls
        call    out_asciiz
        pop     esi
.r:
        ret

align 4
s_con_get_flags:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_get_flags
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, 7
        ret
.r:
        xor     eax, eax
        ret

align 4
s_con_set_flags:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_set_flags
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, 7
        ret     4
.r:
        ret     4

align 4
s_con_get_font_height:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_get_font_height
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, 16
        ret
.r:
        mov     eax, 16
        ret

align 4
s_con_get_cursor_height:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_get_cursor_height
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, 15
        ret
.r:
        xor     eax, eax
        ret

align 4
s_con_set_cursor_height:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_set_cursor_height
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        mov     eax, 15
        ret     4
.r:
        ret     4

align 4
s_con_get_cursor_pos:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_get_cursor_pos
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        push    eax
        mov     eax, [esp+8]
        test    eax, eax
        jz      .y
        mov     dword [eax], 0
.y:
        mov     eax, [esp+12]
        test    eax, eax
        jz      .d
        mov     dword [eax], 0
.d:
        pop     eax
        ret     8
.r:
        ret     8

align 4
s_con_set_cursor_pos:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_set_cursor_pos
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        ret     8
.r:
        ret     8

align 4
s_con_set_title:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_set_title
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        ret     4
.r:
        ret     4

align 4
s_con_get_input:
        call    decide
        cmp     dword [mode], 1
        je      .bridge
        call    load_orig
        mov     esi, n_con_get_input
        call    find_export
        test    eax, eax
        jz      .r
        jmp     eax
.bridge:
        xor     eax, eax
        ret     8
.r:
        xor     eax, eax
        ret     8

; ---------------- printf formatter ----------------
; esi = fmt_printf, edi = pointer to first vararg
fmt_printf:
.next:
        lodsb
        test    al, al
        jz      .done
        cmp     al, '%'
        je      .spec
        call    out_byte
        jmp     .next
.spec:
        mov     dword [f_left], 0
        mov     dword [f_zero], 0
        mov     dword [f_width], 0
        mov     dword [f_prec], -1
.flags:
        lodsb
        cmp     al, '-'
        jne     .f0
        mov     dword [f_left], 1
        jmp     .flags
.f0:
        cmp     al, '0'
        jne     .f1
        mov     dword [f_zero], 1
        jmp     .flags
.f1:
        cmp     al, '+'
        je      .flags
        cmp     al, ' '
        je      .flags
        cmp     al, '#'
        je      .flags
        ; width
        cmp     al, '*'
        jne     .w
        mov     ecx, [edi]
        add     edi, 4
        mov     [f_width], ecx
        lodsb
        jmp     .prec
.w:
        cmp     al, '0'
        jb      .prec
        cmp     al, '9'
        ja      .prec
.wl:
        movzx   ecx, al
        sub     ecx, '0'
        mov     edx, [f_width]
        imul    edx, 10
        add     edx, ecx
        mov     [f_width], edx
        lodsb
        cmp     al, '0'
        jb      .prec
        cmp     al, '9'
        jbe     .wl
.prec:
        cmp     al, '.'
        jne     .len
        mov     dword [f_prec], 0
        lodsb
        cmp     al, '*'
        jne     .pl
        mov     ecx, [edi]
        add     edi, 4
        mov     [f_prec], ecx
        lodsb
        jmp     .len
.pl:
        cmp     al, '0'
        jb      .len
        cmp     al, '9'
        ja      .len
        movzx   ecx, al
        sub     ecx, '0'
        mov     edx, [f_prec]
        imul    edx, 10
        add     edx, ecx
        mov     [f_prec], edx
        lodsb
        jmp     .pl
.len:
        cmp     al, 'h'
        je      .lenskip
        cmp     al, 'l'
        je      .lenskip
        cmp     al, 'z'
        je      .lenskip
        jmp     .conv
.lenskip:
        lodsb
        jmp     .len
.conv:
        cmp     al, '%'
        jne     .c
        mov     al, '%'
        call    out_byte
        jmp     .next
.c:
        cmp     al, 'c'
        jne     .s
        mov     eax, [edi]
        add     edi, 4
        call    out_byte
        jmp     .next
.s:
        cmp     al, 's'
        jne     .d
        push    esi
        mov     esi, [edi]
        add     edi, 4
        test    esi, esi
        jnz     .sn
        mov     esi, null_str
.sn:
        ; length
        push    edi
        xor     ecx, ecx
.sl:
        cmp     byte [esi+ecx], 0
        je      .sle
        inc     ecx
        jmp     .sl
.sle:
        mov     edx, [f_prec]
        cmp     edx, -1
        je      .sp
        cmp     ecx, edx
        jbe     .sp
        mov     ecx, edx
.sp:
        mov     [f_len], ecx
        push    ecx             ; pad_left clobbers ecx; keep %s length so it stops at NUL
        call    pad_left
        pop     ecx
        call    out_buf
        call    pad_right
        pop     edi
        pop     esi
        jmp     .next
.d:
        cmp     al, 'd'
        je      .signed
        cmp     al, 'i'
        je      .signed
        cmp     al, 'u'
        je      .unsigned
        cmp     al, 'x'
        je      .hex
        cmp     al, 'X'
        je      .hex
        cmp     al, 'p'
        je      .hex
        ; unknown: print char
        call    out_byte
        jmp     .next
.signed:
        mov     eax, [edi]
        add     edi, 4
        mov     dword [f_neg], 0
        test    eax, eax
        jns     .unum
        neg     eax
        mov     dword [f_neg], 1
        jmp     .unum
.unsigned:
        mov     eax, [edi]
        add     edi, 4
        mov     dword [f_neg], 0
        jmp     .unum
.hex:
        mov     eax, [edi]
        add     edi, 4
        mov     dword [f_neg], 0
        mov     ecx, 16
        jmp     .num
.unum:
        mov     ecx, 10
.num:
        push    esi
        push    edi
        mov     edi, num_buf + 31
        mov     byte [edi], 0
        mov     esi, edi
        test    eax, eax
        jnz     .nl
        dec     esi
        mov     byte [esi], '0'
        jmp     .nd
.nl:
        xor     edx, edx
        div     ecx
        cmp     dl, 10
        jb      .dig
        add     dl, 'a'-10
        jmp     .st
.dig:
        add     dl, '0'
.st:
        dec     esi
        mov     [esi], dl
        test    eax, eax
        jnz     .nl
.nd:
        ; esi = start
        mov     ecx, num_buf + 31
        sub     ecx, esi
        cmp     dword [f_neg], 0
        je      .nosign
        ; include sign in length
        inc     ecx
.nosign:
        mov     [f_len], ecx
        push    esi
        call    pad_left
        pop     esi
        cmp     dword [f_neg], 0
        je      .nos2
        push    eax
        mov     al, '-'
        call    out_byte
        pop     eax
.nos2:
        mov     ecx, num_buf + 31
        sub     ecx, esi
        call    out_buf
        call    pad_right
        pop     edi
        pop     esi
        jmp     .next
.done:
        ret

; pad spaces before if right aligned
pad_left:
        cmp     dword [f_left], 0
        jne     .r
        mov     ecx, [f_width]
        sub     ecx, [f_len]
        jle     .r
        push    eax
.l:
        mov     al, ' '
        cmp     dword [f_zero], 0
        je      .sp
        mov     al, '0'
.sp:
        call    out_byte
        loop    .l
        pop     eax
.r:
        ret

pad_right:
        cmp     dword [f_left], 0
        je      .r
        mov     ecx, [f_width]
        sub     ecx, [f_len]
        jle     .r
        push    eax
.l:
        mov     al, ' '
        call    out_byte
        loop    .l
        pop     eax
.r:
        ret

section '.data' data readable writable

include 'export.inc'

; data in code section is fine for Kolibri flat DLL? keep here
shm_name        db 'KOSSSHCON',0
orig_path       db '/sys/lib/congui.obj',0
ansi_cls        db 27,'[2J',27,'[H',0
null_str        db '(null)',0

n_con_init              db 'con_init',0
n_con_printf            db 'con_printf',0
n_con_write_asciiz      db 'con_write_asciiz',0
n_con_write_string      db 'con_write_string',0
n_con_getch2            db 'con_getch2',0
n_con_getch             db 'con_getch',0
n_con_kbhit             db 'con_kbhit',0
n_con_gets              db 'con_gets',0
n_con_gets2             db 'con_gets2',0
n_con_exit              db 'con_exit',0
n_con_cls               db 'con_cls',0
n_con_get_flags         db 'con_get_flags',0
n_con_set_flags         db 'con_set_flags',0
n_con_get_font_height   db 'con_get_font_height',0
n_con_get_cursor_height db 'con_get_cursor_height',0
n_con_set_cursor_height db 'con_set_cursor_height',0
n_con_get_cursor_pos    db 'con_get_cursor_pos',0
n_con_set_cursor_pos    db 'con_set_cursor_pos',0
n_con_set_title         db 'con_set_title',0
n_con_get_input         db 'con_get_input',0

mode            dd 0
shm             dd 0
orig_exp        dd 0
orig_tried      dd 0
f_left          dd 0
f_zero          dd 0
f_width         dd 0
f_prec          dd 0
f_len           dd 0
f_neg           dd 0
num_buf         rb 32

align 4
data export
export 'console.dll', \
        s_START, 'START', \
        s_con_init, 'con_init', \
        s_con_write_asciiz, 'con_write_asciiz', \
        s_con_write_string, 'con_write_string', \
        s_con_printf, 'con_printf', \
        s_con_exit, 'con_exit', \
        s_con_get_flags, 'con_get_flags', \
        s_con_set_flags, 'con_set_flags', \
        s_con_kbhit, 'con_kbhit', \
        s_con_getch, 'con_getch', \
        s_con_getch2, 'con_getch2', \
        s_con_gets, 'con_gets', \
        s_con_gets2, 'con_gets2', \
        s_con_get_font_height, 'con_get_font_height', \
        s_con_get_cursor_height, 'con_get_cursor_height', \
        s_con_set_cursor_height, 'con_set_cursor_height', \
        s_con_cls, 'con_cls', \
        s_con_get_cursor_pos, 'con_get_cursor_pos', \
        s_con_set_cursor_pos, 'con_set_cursor_pos', \
        s_con_set_title, 'con_set_title', \
        s_con_get_input, 'con_get_input'
end data

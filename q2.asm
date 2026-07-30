.intel_syntax noprefix
.global _start

.section .data
filename:
    .asciz "sensor_readings.txt"
msg_total:
    .ascii "Total records: "
msg_total_len = . - msg_total
msg_valid:
    .ascii "Valid records: "
msg_valid_len = . - msg_valid
newline:
    .byte 10
err_open:
    .ascii "Error: cannot open sensor_readings.txt\n"
err_open_len = . - err_open
err_read:
    .ascii "Error: failed to read file\n"
err_read_len = . - err_read

.section .bss
.lcomm buffer, 4096
.lcomm total_count, 4
.lcomm valid_count, 4
.lcomm numbuf, 16
.lcomm bytes_read, 4

.section .text
_start:
    mov dword ptr [total_count], 0
    mov dword ptr [valid_count], 0

    mov rax, 2
    lea rdi, [filename]
    mov rsi, 0
    mov rdx, 0
    syscall
    cmp rax, 0
    jl open_fail
    mov r12, rax

    mov rax, 0
    mov rdi, r12
    lea rsi, [buffer]
    mov rdx, 4096
    syscall
    cmp rax, 0
    jl read_fail
    mov dword ptr [bytes_read], eax

    mov rax, 3
    mov rdi, r12
    syscall

    lea rsi, [buffer]
    mov ecx, dword ptr [bytes_read]
    xor r8d, r8d
    xor r9d, r9d
    xor r10d, r10d

process_loop:
    cmp ecx, 0
    jle finish_count
    mov al, byte ptr [rsi]
    cmp al, 13
    je handle_cr
    cmp al, 10
    je handle_lf
    mov r8d, 1
    inc rsi
    dec ecx
    jmp process_loop

handle_cr:
    cmp ecx, 1
    jle line_end
    cmp byte ptr [rsi + 1], 10
    jne line_end
    inc rsi
    dec ecx
    jmp line_end

handle_lf:
line_end:
    inc r9d
    cmp r8d, 0
    je after_line
    inc r10d
after_line:
    xor r8d, r8d
    inc rsi
    dec ecx
    jmp process_loop

finish_count:
    cmp dword ptr [bytes_read], 0
    je store_counts
    cmp r8d, 0
    je maybe_trailing
    inc r9d
    inc r10d
    jmp store_counts

maybe_trailing:
    mov eax, dword ptr [bytes_read]
    cmp eax, 0
    jle store_counts
    lea rsi, [buffer]
    add rsi, rax
    dec rsi
    mov al, byte ptr [rsi]
    cmp al, 10
    je store_counts
    cmp al, 13
    je store_counts
    inc r9d

store_counts:
    mov dword ptr [total_count], r9d
    mov dword ptr [valid_count], r10d

    mov rax, 1
    mov rdi, 1
    lea rsi, [msg_total]
    mov rdx, msg_total_len
    syscall

    mov eax, dword ptr [total_count]
    call print_uint
    call print_nl

    mov rax, 1
    mov rdi, 1
    lea rsi, [msg_valid]
    mov rdx, msg_valid_len
    syscall

    mov eax, dword ptr [valid_count]
    call print_uint
    call print_nl

    mov rax, 60
    xor rdi, rdi
    syscall

open_fail:
    mov rax, 1
    mov rdi, 2
    lea rsi, [err_open]
    mov rdx, err_open_len
    syscall
    mov rax, 60
    mov rdi, 1
    syscall

read_fail:
    mov rax, 3
    mov rdi, r12
    syscall
    mov rax, 1
    mov rdi, 2
    lea rsi, [err_read]
    mov rdx, err_read_len
    syscall
    mov rax, 60
    mov rdi, 1
    syscall

print_nl:
    mov rax, 1
    mov rdi, 1
    lea rsi, [newline]
    mov rdx, 1
    syscall
    ret

print_uint:
    lea rdi, [numbuf]
    add rdi, 15
    mov byte ptr [rdi], 0
    mov ebx, 10
    xor ecx, ecx
    test eax, eax
    jnz convert_loop
    dec rdi
    mov byte ptr [rdi], '0'
    inc ecx
    jmp write_num

convert_loop:
    xor edx, edx
    div ebx
    add dl, '0'
    dec rdi
    mov byte ptr [rdi], dl
    inc ecx
    test eax, eax
    jnz convert_loop

write_num:
    mov rax, 1
    mov rsi, rdi
    mov rdi, 1
    mov edx, ecx
    syscall
    ret

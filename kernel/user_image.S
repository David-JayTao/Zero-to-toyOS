/* 将单独链接的用户裸二进制作为内核只读数据。 */
.section .rodata.user, "a"
.balign 8
.globl user_image
.globl user_image_end
user_image:
    .incbin "build/user.bin"
user_image_end:

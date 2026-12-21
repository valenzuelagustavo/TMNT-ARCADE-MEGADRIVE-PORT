| (08/12) Rutina de SRAM que corre desde la RAM (DEVLOG 325). Fuente de hsRamCode en src/hiscore.c.
| Ensamblar:  m68k-linux-gnu-as -m68000 -o hs_sram_ram.o hs_sram_ram.s
|             m68k-linux-gnu-objcopy -O binary -j .text hs_sram_ram.o hs_sram_ram.bin   (126 bytes = 63 palabras)
| u32 f(u8* buf, u32 write, u32 size):  SRAM_enable (0xA130F1 = 1); escribe con verificacion (3 intentos) o lee size bytes
| impares desde 0x200001; SRAM_disable; d0 = 1 si anduvo. Guarda d2-d5 / a2.
    .text
    .globl hsram
hsram:
    movem.l %d2-%d5/%a2,-(%sp)        | 20 bytes salvados: args en 24(%sp)=buf, 28(%sp)=write, 32(%sp)=size
    move.l  24(%sp),%a2
    move.l  28(%sp),%d4
    move.l  32(%sp),%d5
    subq.l  #1,%d5                    | size-1 para dbra
    move.b  #1,0xA130F1               | SRAM_enable
    tst.l   %d4
    beq.w   rd
    moveq   #2,%d3                    | 3 intentos
try:
    move.l  %a2,%a0
    lea     0x200001,%a1
    move.w  %d5,%d2
wl: move.b  (%a0)+,(%a1)
    addq.l  #2,%a1
    dbra    %d2,wl
    move.l  %a2,%a0
    lea     0x200001,%a1
    move.w  %d5,%d2
vl: move.b  (%a1),%d0
    cmp.b   (%a0)+,%d0
    bne.w   bad
    addq.l  #2,%a1
    dbra    %d2,vl
    moveq   #1,%d0
    bra.w   done
bad:
    dbra    %d3,try
    moveq   #0,%d0
    bra.w   done
rd:
    move.l  %a2,%a0
    lea     0x200001,%a1
    move.w  %d5,%d2
rl: move.b  (%a1),(%a0)+
    addq.l  #2,%a1
    dbra    %d2,rl
    moveq   #1,%d0
done:
    move.b  #0,0xA130F1               | SRAM_disable
    movem.l (%sp)+,%d2-%d5/%a2
    rts

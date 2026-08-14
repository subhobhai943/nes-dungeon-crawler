; ---------------------------------------------------------------------------
; crt0.s - NES Startup Code, Interrupts, and Hardware Driver for cc65
; ---------------------------------------------------------------------------

.export _exit, __STARTUP__:absolute = 1
.export _ppu_off, _ppu_on_all, _ppu_wait_nmi, _vram_adr, _vram_put, _vram_fill, _vram_write
.export _pal_bg, _pal_spr, _pal_col, _pal_clear, _oam_clear, _oam_spr, _oam_meta_spr
.export _pad_poll, _pad_state_get, _pad_trigger, _scroll, _set_vram_update, _flush_vram_update
.export _apu_init, _sfx_play, _music_step
.exportzp _nmi_counter, _pad_state, _pad_state_prev, _pad_new

.import _main
.import __RAM_START__, __RAM_SIZE__
.import __DATA_LOAD__, __DATA_RUN__, __DATA_SIZE__
.import __BSS_LOAD__, __BSS_RUN__, __BSS_SIZE__

; Zeropage variables for cc65
.importzp sp, sreg, regsave, regbank, tmp1, tmp2, tmp3, tmp4, ptr1, ptr2, ptr3, ptr4
.import popa, popax

; PPU Registers
PPU_CTRL    = $2000
PPU_MASK    = $2001
PPU_STATUS  = $2002
OAM_ADDR    = $2003
OAM_DATA    = $2004
PPU_SCROLL  = $2005
PPU_ADDR    = $2006
PPU_DATA    = $2007
OAM_DMA     = $4014

; APU Registers
APU_PULSE1_CTRL = $4000
APU_PULSE1_RAMP = $4001
APU_PULSE1_FT   = $4002
APU_PULSE1_CT   = $4003
APU_PULSE2_CTRL = $4004
APU_PULSE2_RAMP = $4005
APU_PULSE2_FT   = $4006
APU_PULSE2_CT   = $4007
APU_TRI_CTRL    = $4008
APU_TRI_FT      = $400A
APU_TRI_CT      = $400B
APU_NOISE_CTRL  = $400C
APU_NOISE_FREQ  = $400E
APU_NOISE_LEN   = $400F
APU_STATUS      = $4015
JOYPAD1         = $4016
JOYPAD2         = $4017

; ===========================================================================
; iNES 16-byte Header
; ===========================================================================
.segment "HEADER"
    .byte "NES", $1A        ; Identification string
    .byte 2                 ; 2 x 16KB PRG ROM = 32KB
    .byte 1                 ; 1 x 8KB CHR ROM = 8KB
    .byte $01               ; Mapper 0 (NROM), Vertical Mirroring
    .byte $00               ; Mapper 0, PlayChoice/VS Unisystem = 0
    .byte 0, 0, 0, 0, 0, 0, 0, 0 ; Padding

; ===========================================================================
; Zero Page Variables
; ===========================================================================
.segment "ZEROPAGE"
_nmi_counter:       .res 1
_nmi_ready:         .res 1
_pad_state:         .res 2
_pad_state_prev:    .res 2
_pad_new:           .res 2
_oam_off:           .res 1
_ppu_ctrl_val:      .res 1
_ppu_mask_val:      .res 1
_scroll_x:          .res 1
_scroll_y:          .res 1
_pal_update_flag:   .res 1
_vram_buf_len:      .res 1
_sfx_timer:         .res 4
_sfx_id:            .res 4

; ===========================================================================
; RAM Variables
; ===========================================================================
.segment "BSS"
_palette_ram:       .res 32
_vram_update_buf:   .res 64

; ===========================================================================
; Startup & Reset Vector
; ===========================================================================
.segment "STARTUP"

_exit:
reset:
    sei                     ; Disable IRQs
    cld                     ; Clear decimal mode
    ldx #$40
    stx $4017               ; Disable APU frame IRQ

    ; Initialize stack pointer to $01FF
    ldx #$FF
    txs

    ; Clear PPU registers
    inx                     ; X = 0
    stx PPU_CTRL
    stx PPU_MASK
    stx $4010               ; Disable DMC IRQs

    ; 1st VBlank wait (PPU warm up)
:   bit PPU_STATUS
    bpl :-

    ; Clear CPU RAM ($0000 - $07FF) except stack
    txa
clear_ram:
    sta $0000, x
    sta $0200, x
    sta $0300, x
    sta $0400, x
    sta $0500, x
    sta $0600, x
    sta $0700, x
    inx
    bne clear_ram

    ; Put all 64 sprites offscreen at Y = $EF
    ldx #0
    lda #$EF
clear_oam_loop:
    sta $0200, x
    inx
    inx
    inx
    inx
    bne clear_oam_loop

    ; 2nd VBlank wait (PPU is ready)
:   bit PPU_STATUS
    bpl :-

    ; Copy initialized DATA segment from ROM to RAM
    lda #<__DATA_LOAD__
    sta ptr1
    lda #>__DATA_LOAD__
    sta ptr1+1
    lda #<__DATA_RUN__
    sta ptr2
    lda #>__DATA_RUN__
    sta ptr2+1
    ldy #0
    ldx #>__DATA_SIZE__
    beq copy_data_remainder
copy_data_page:
    lda (ptr1), y
    sta (ptr2), y
    iny
    bne copy_data_page
    inc ptr1+1
    inc ptr2+1
    dex
    bne copy_data_page
copy_data_remainder:
    ldx #<__DATA_SIZE__
    beq copy_data_done
copy_data_byte:
    lda (ptr1), y
    sta (ptr2), y
    iny
    dex
    bne copy_data_byte
copy_data_done:

    ; Initialize cc65 C stack pointer to end of RAM ($07FF)
    lda #<($0800)
    sta sp
    lda #>($0800)
    sta sp+1

    ; Initialize PPU control defaults: NMI on, BG at $0000, SPR at $1000
    lda #%10001000          ; NMI on, BG at $0000 (bit 4=0), SPR at $1000 (bit 3=1)
    sta _ppu_ctrl_val
    sta PPU_CTRL
    lda #%00011110          ; Enable BG & SPR, show left 8px
    sta _ppu_mask_val

    ; Initialize APU
    jsr _apu_init

    ; Jump to C main function
    jsr _main

    ; If main returns, loop forever
endless:
    jmp endless

; ===========================================================================
; NMI Interrupt Handler (VBlank)
; ===========================================================================
.segment "CODE"
nmi:
    pha
    txa
    pha
    tya
    pha

    lda _nmi_ready
    beq nmi_skip_render

    ; 1. OAM DMA transfer (copies $0200-$02FF to PPU sprite memory)
    lda #0
    sta OAM_ADDR
    lda #$02
    sta OAM_DMA

    ; 2. Palette transfer if updated
    lda _pal_update_flag
    beq check_vram_buf
    bit PPU_STATUS
    lda #$3F
    sta PPU_ADDR
    lda #$00
    sta PPU_ADDR
    ldx #0
pal_copy_loop:
    lda _palette_ram, x
    sta PPU_DATA
    inx
    cpx #32
    bne pal_copy_loop
    lda #0
    sta _pal_update_flag

    ; 3. Buffered VRAM writes (if any)
check_vram_buf:
    lda _vram_buf_len
    beq nmi_apply_scroll
    ; Format of buffer: [AddrHi, AddrLo, Length, Data...]
    ldx #0
vram_buf_exec:
    lda _vram_update_buf, x
    sta PPU_ADDR
    inx
    lda _vram_update_buf, x
    sta PPU_ADDR
    inx
    lda _vram_update_buf, x
    tay
    inx
vram_buf_bytes:
    lda _vram_update_buf, x
    sta PPU_DATA
    inx
    dey
    bne vram_buf_bytes
    cpx _vram_buf_len
    bcc vram_buf_exec
    lda #0
    sta _vram_buf_len

    ; 4. Restore scroll and PPU CTRL
nmi_apply_scroll:
    bit PPU_STATUS          ; Reset write flip-flop latch
    lda _ppu_ctrl_val
    sta PPU_CTRL
    lda _ppu_mask_val
    sta PPU_MASK
    lda _scroll_x
    sta PPU_SCROLL
    lda _scroll_y
    sta PPU_SCROLL

    lda #0
    sta _nmi_ready

nmi_skip_render:
    ; Increment frame counter
    inc _nmi_counter

    ; Update APU sound effects/music
    jsr _music_step

    pla
    tay
    pla
    tax
    pla
    rti

; ===========================================================================
; IRQ Handler (unused)
; ===========================================================================
irq:
    rti

; ===========================================================================
; PPU & Hardware Library Functions (Called from C)
; ===========================================================================

; void ppu_off(void);
_ppu_off:
    lda #0
    sta PPU_MASK
    sta _ppu_mask_val
    rts

; void ppu_on_all(void);
_ppu_on_all:
    lda #%00011110          ; Show BG, SPR, left 8px
    sta _ppu_mask_val
    sta PPU_MASK
    rts

; void ppu_wait_nmi(void);
_ppu_wait_nmi:
    lda #1
    sta _nmi_ready
    lda _nmi_counter
:   cmp _nmi_counter
    beq :-
    rts

; void scroll(unsigned char x, unsigned char y);
_scroll:
    sta _scroll_y
    jsr popa
    sta _scroll_x
    rts

; void vram_adr(unsigned int adr);
_vram_adr:
    bit PPU_STATUS          ; Reset write flip-flop
    stx PPU_ADDR            ; High byte FIRST!
    sta PPU_ADDR            ; Low byte SECOND!
    rts

; void vram_put(unsigned char val);
_vram_put:
    sta PPU_DATA
    rts

; void vram_fill(unsigned char val, unsigned int count);
_vram_fill:
    sta ptr2                ; count lo (passed in A)
    stx ptr2+1              ; count hi (passed in X)
    jsr popa                ; val (passed on stack)
    sta ptr1                ; val
    ldy ptr2                ; count lo
    ldx ptr2+1              ; count hi
    beq fill_partial
fill_page:
    lda ptr1
    sta PPU_DATA
    dey
    bne fill_page
    dex
    bne fill_page
fill_partial:
    cpy #0
    beq fill_done
fill_rem:
    lda ptr1
    sta PPU_DATA
    dey
    bne fill_rem
fill_done:
    rts

; void vram_write(const unsigned char *src, unsigned int size);
_vram_write:
    sta ptr2                ; size lo
    stx ptr2+1              ; size hi
    jsr popax
    sta ptr1                ; src lo
    stx ptr1+1              ; src hi
    ldy #0
    ldx ptr2+1
    beq write_rem
write_page:
    lda (ptr1), y
    sta PPU_DATA
    iny
    bne write_page
    inc ptr1+1
    dex
    bne write_page
write_rem:
    ldx ptr2
    beq write_end
write_byte:
    lda (ptr1), y
    sta PPU_DATA
    iny
    dex
    bne write_byte
write_end:
    rts

; void pal_bg(const unsigned char *data);
_pal_bg:
    sta ptr1
    stx ptr1+1
    ldy #0
:   lda (ptr1), y
    sta _palette_ram, y
    iny
    cpy #16
    bne :-
    lda #1
    sta _pal_update_flag
    rts

; void pal_spr(const unsigned char *data);
_pal_spr:
    sta ptr1
    stx ptr1+1
    ldy #0
:   lda (ptr1), y
    sta _palette_ram + 16, y
    iny
    cpy #16
    bne :-
    lda #1
    sta _pal_update_flag
    rts

; void pal_col(unsigned char idx, unsigned char color);
_pal_col:
    sta tmp1                ; color
    jsr popa
    and #$1F
    tax
    lda tmp1
    sta _palette_ram, x
    lda #1
    sta _pal_update_flag
    rts

; void pal_clear(void);
_pal_clear:
    ldx #0
    lda #$0F                ; Black
:   sta _palette_ram, x
    inx
    cpx #32
    bne :-
    lda #1
    sta _pal_update_flag
    rts

; void oam_clear(void);
_oam_clear:
    ldx #0
    lda #$EF                ; Offscreen Y
:   sta $0200, x
    inx
    inx
    inx
    inx
    bne :-
    stx _oam_off
    rts

; void oam_spr(unsigned char x, unsigned char y, unsigned char chr, unsigned char attr);
_oam_spr:
    sta tmp1                ; attr
    jsr popa
    sta tmp2                ; chr
    jsr popa
    sta tmp3                ; y
    jsr popa
    sta tmp4                ; x
    ldx _oam_off
    cpx #240                ; Max 60 sprites
    bcs spr_overflow
    lda tmp3
    sta $0200, x            ; Y
    lda tmp2
    sta $0201, x            ; Tile
    lda tmp1
    sta $0202, x            ; Attribute
    lda tmp4
    sta $0203, x            ; X
    txa
    clc
    adc #4
    sta _oam_off
spr_overflow:
    rts

; void oam_meta_spr(unsigned char x, unsigned char y, const unsigned char *metaspr);
; Metasprite array format: [dx, dy, tile, attr], ends with dy = 128 ($80)
_oam_meta_spr:
    sta ptr1                ; metaspr ptr lo
    stx ptr1+1              ; metaspr ptr hi
    jsr popa
    sta tmp2                ; base y
    jsr popa
    sta tmp1                ; base x
    ldx _oam_off
    ldy #0
meta_loop:
    lda (ptr1), y           ; dx
    iny
    sta tmp3
    lda (ptr1), y           ; dy
    iny
    cmp #$80                ; End marker?
    beq meta_done
    cpx #240
    bcs meta_skip_tile

    ; Compute Y = base_y + dy
    clc
    adc tmp2
    sta $0200, x            ; OAM Y

    ; Tile ID
    lda (ptr1), y
    sta $0201, x            ; OAM Tile
    iny

    ; Attr
    lda (ptr1), y
    sta $0202, x            ; OAM Attr
    iny

    ; Compute X = base_x + dx
    lda tmp1
    clc
    adc tmp3
    sta $0203, x            ; OAM X

    inx
    inx
    inx
    inx
    jmp meta_loop

meta_skip_tile:
    iny                     ; skip tile
    iny                     ; skip attr
    jmp meta_loop

meta_done:
    stx _oam_off
    rts

; void set_vram_update(const unsigned char *buf);
_set_vram_update:
    rts

; void flush_vram_update(void);
_flush_vram_update:
    rts

; unsigned char pad_poll(unsigned char pad);
_pad_poll:
    tax                     ; pad 0 or 1
    lda _pad_state, x
    sta _pad_state_prev, x

    ; Strobe gamepad latch
    lda #1
    sta JOYPAD1
    lda #0
    sta JOYPAD1

    lda #0
    sta tmp1

    ldy #8
pad_read_loop:
    lda JOYPAD1, x          ; Bit 0 has button state
    lsr a                   ; Shift bit 0 into Carry
    rol tmp1                ; Shift Carry into tmp1 from LSB to MSB
    dey
    bne pad_read_loop

    lda tmp1
    sta _pad_state, x

    ; Calculate newly pressed buttons: new = current & ~prev
    lda _pad_state_prev, x
    eor #$FF
    and _pad_state, x
    sta _pad_new, x

    lda _pad_state, x
    ldx #0
    rts

; unsigned char pad_state(unsigned char pad);
_pad_state_get:
    tax
    lda _pad_state, x
    ldx #0
    rts

; unsigned char pad_trigger(unsigned char pad);
_pad_trigger:
    tax
    lda _pad_new, x
    ldx #0
    rts

; ===========================================================================
; NES APU Sound Driver
; ===========================================================================
_apu_init:
    lda #$0F                ; Enable Pulse 1, Pulse 2, Triangle, Noise
    sta APU_STATUS
    lda #$30                ; Halt counters, duty 0, silent
    sta APU_PULSE1_CTRL
    sta APU_PULSE2_CTRL
    sta APU_NOISE_CTRL
    lda #$80
    sta APU_TRI_CTRL
    lda #0
    sta _sfx_timer
    sta _sfx_timer+1
    sta _sfx_timer+2
    sta _sfx_timer+3
    rts

; void sfx_play(unsigned char sfx_id, unsigned char channel);
_sfx_play:
    sta tmp1                ; channel (0=Pulse1, 1=Pulse2, 2=Triangle, 3=Noise)
    jsr popa
    sta tmp2                ; sfx_id

    ldx tmp1
    cpx #4
    bcc sfx_valid
    rts
sfx_valid:

    lda tmp2
    sta _sfx_id, x

    ; SFX Definitions:
    ; 1 = Sword Swing (Noise burst + fast sweep down)
    ; 2 = Enemy Hit / Monster Hurt (Noise crunch)
    ; 3 = Hero Hurt / Damage (Low noise grunt)
    ; 4 = Coin / Gem Pickup (Pulse high double beep)
    ; 5 = Key Pickup / Chest Open (Pulse chime)
    ; 6 = Door Unlock (Pulse sweep fanfare)
    ; 7 = Boss Roar / Earthquake (Deep noise rumble)
    ; 8 = Boss Fireball (Noise flame hiss)
    ; 9 = Game Over Fanfare
    ; 10 = Victory Fanfare

    cmp #1                  ; Sword Slash
    bne sfx_chk2
    lda #8
    sta _sfx_timer+3        ; Noise channel
    lda #$0F
    sta APU_NOISE_CTRL
    lda #$04
    sta APU_NOISE_FREQ
    lda #$08
    sta APU_NOISE_LEN
    rts

sfx_chk2:
    cmp #2                  ; Enemy Hit
    bne sfx_chk3
    lda #10
    sta _sfx_timer+3
    lda #$0E
    sta APU_NOISE_CTRL
    lda #$09
    sta APU_NOISE_FREQ
    lda #$18
    sta APU_NOISE_LEN
    rts

sfx_chk3:
    cmp #3                  ; Hero Hurt
    bne sfx_chk4
    lda #16
    sta _sfx_timer+3
    lda #$0F
    sta APU_NOISE_CTRL
    lda #$0E
    sta APU_NOISE_FREQ
    lda #$18
    sta APU_NOISE_LEN
    rts

sfx_chk4:
    cmp #4                  ; Coin Pickup
    bne sfx_chk5
    lda #12
    sta _sfx_timer+1        ; Pulse 2
    lda #$8E                ; 50% duty, decay off, vol 14
    sta APU_PULSE2_CTRL
    lda #$80
    sta APU_PULSE2_FT       ; High pitch
    lda #$08
    sta APU_PULSE2_CT
    rts

sfx_chk5:
    cmp #5                  ; Key Grab / Chest
    bne sfx_chk6
    lda #20
    sta _sfx_timer+0        ; Pulse 1
    lda #$9F
    sta APU_PULSE1_CTRL
    lda #$B0
    sta APU_PULSE1_FT
    lda #$08
    sta APU_PULSE1_CT
    rts

sfx_chk6:
    cmp #6                  ; Door Unlock
    bne sfx_chk7
    lda #24
    sta _sfx_timer+0
    lda #$9E
    sta APU_PULSE1_CTRL
    lda #$40
    sta APU_PULSE1_FT
    lda #$08
    sta APU_PULSE1_CT
    rts

sfx_chk7:
    cmp #7                  ; Boss Roar
    bne sfx_chk8
    lda #30
    sta _sfx_timer+3
    lda #$0F
    sta APU_NOISE_CTRL
    lda #$0F                ; Lowest noise pitch
    sta APU_NOISE_FREQ
    lda #$18
    sta APU_NOISE_LEN
    rts

sfx_chk8:
    cmp #8                  ; Fireball
    bne sfx_done
    lda #14
    sta _sfx_timer+3
    lda #$0C
    sta APU_NOISE_CTRL
    lda #$07
    sta APU_NOISE_FREQ
    lda #$08
    sta APU_NOISE_LEN

sfx_done:
    rts

; Called every frame in NMI
_music_step:
    ; Decrement SFX channel timers
    ldx #0
sfx_step_loop:
    lda _sfx_timer, x
    beq sfx_channel_next
    dec _sfx_timer, x
    bne sfx_channel_next
    ; Turn off channel when timer hits 0
    cpx #0
    bne :+
    lda #$30
    sta APU_PULSE1_CTRL
    jmp sfx_channel_next
:   cpx #1
    bne :+
    lda #$30
    sta APU_PULSE2_CTRL
    jmp sfx_channel_next
:   cpx #3
    bne sfx_channel_next
    lda #$30
    sta APU_NOISE_CTRL
sfx_channel_next:
    inx
    cpx #4
    bne sfx_step_loop
    rts

; ===========================================================================
; Interrupt Vector Table ($FFFA - $FFFF)
; ===========================================================================
.segment "VECTORS"
    .word nmi               ; $FFFA: NMI vector
    .word reset             ; $FFFC: Reset vector
    .word irq               ; $FFFE: IRQ/BRK vector

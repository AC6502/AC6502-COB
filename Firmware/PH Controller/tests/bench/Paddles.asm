; =============================================================================
;   Paddles: the Paddle Helper's test program
; =============================================================================
;   Shows a pair of paddles read both ways, ten times a second: by the SID, and
;   by the Paddle Helper's ATmega328 on a GPIO port. S takes 10,000 readings
;   and says how many were bad and how far each paddle wandered.
;
;   Runs from BASIC on BIOS 1.9 or 2.3.0, or later, on the screen or over
;   serial. ReadSet and Ask are the part to copy into a program of your own.
; =============================================================================

.setcpu "65C02"

; --- The Kernal ---
Chrout        := $A000        ; Print A
ReadBuffer    := $A009        ; A = the next key typed
BufferSize    := $A00C        ; A = how many are waiting
SysDelay      := $A075        ; Wait A (low), X (high) hundredths of a second
PrintStr      := $A090        ; Print the string at A (low), Y (high)
PrintCRLF     := $A093
PrintDecU16   := $A096        ; Print A (low), X (high) in decimal
KBDisable     := $A099        ; Take the GPIO ports from the keyboard
KBEnable      := $A09C        ; Give them back
HW_PRESENT    := $030D        ; What the BIOS found
HW_GPIO       = %00100000
HW_SID        = %01000000

; --- The hardware ---
GPIO_PORTB    := $9400        ; and GPIO_PORTA is the byte after it
GPIO_PCR      := $940C
SID_PADDLE_X  := $9819
SID_PADDLE_Y  := $981A

SETS          = 10000         ; How many S takes

.segment "CODE"

  .byte $0A, $08, $0A, $00, $A5, "2060", $00, $00, $00   ; 10 SYS 2060

Start:
  stz Port
  lda #<Title
  ldy #>Title
  jsr PrintStr

Live:
  jsr ReadSid
  jsr ReadSet
  php
  lda SidX
  ldx SidY
  ldy HasSid
  jsr PrintPair
  jsr Space
  jsr Space
  plp
  bcs @NoHelper
  lda PaddleX
  ldx PaddleY
  ldy #1
  jsr PrintPair
  jsr PrintButtons
  bra @EndLine
@NoHelper:
  lda #<NoHelper
  ldy #>NoHelper
  jsr PrintStr
@EndLine:
  lda #$0D                    ; Back to the start of the same line
  jsr Chrout
  lda #10
  ldx #0
  jsr SysDelay
  jsr BufferSize
  beq Live
  jsr ReadBuffer
  and #$DF                    ; Capitals and small letters alike
  cmp #'P'
  beq OtherPort
  cmp #'S'
  beq Soak
  cmp #'Q'
  bne Live
  jsr PrintCRLF
  rts

OtherPort:
  jsr PrintCRLF
  lda Port
  eor #1
  sta Port
  jsr PrintPort
  jsr PrintCRLF
  bra Live

; -----------------------------------------------------------------------------
;   S: SETS readings, as fast as they come
; -----------------------------------------------------------------------------
Soak:
  jsr PrintCRLF
  lda #<Reading
  ldy #>Reading
  jsr PrintStr
  ldx #3
@Clear:
  stz Most,x
  lda #$FF
  sta Least,x
  dex
  bpl @Clear
  stz Bad
  stz Bad+1
  lda #<SETS
  sta Count
  lda #>SETS
  sta Count+1

  bra @Next

@BadSet:
  inc Bad
  bne @Wait
  inc Bad+1
@Wait:
  lda #2                      ; 20 ms, and the helper is ready to start again
  ldx #0
  jsr SysDelay
  lda Bad+1
  bne @Sid
  lda Bad
  cmp #20
  bne @Sid
  lda Count+1                 ; The first 20 all bad: there's nothing there
  cmp #>(SETS - 19)
  bne @Sid
  lda Count
  cmp #<(SETS - 19)
  bne @Sid
  lda #<NoHelper
  ldy #>NoHelper
  jsr PrintStr
  jsr PrintCRLF
  jmp Live

@Next:
  jsr ReadSid
  jsr ReadSet
  bcs @BadSet
  ldx #1                      ; The helper's two, then the SID's
  jsr Track
@Sid:
  ldx #3
  jsr Track
  lda Count
  bne @Low
  dec Count+1
@Low:
  dec Count
  lda Count
  ora Count+1
  beq @Done
  jmp @Next
@Done:
  lda Bad
  ldx Bad+1
  jsr PrintDecU16
  lda #<BadMsg
  ldy #>BadMsg
  jsr PrintStr
  ldx #0
@Row:
  phx
  txa
  asl
  tax
  lda RowNames,x
  ldy RowNames+1,x
  jsr PrintStr
  plx
  phx
  lda Least,x
  jsr Print3
  lda #<To
  ldy #>To
  jsr PrintStr
  plx
  phx
  lda Most,x
  jsr Print3
  jsr PrintCRLF
  plx
  inx
  cpx #4
  bne @Row
  jmp Live

; Widen paddle X's (Values,x - 1) and Y's (Values,x) range to take in what they read
Track:
  jsr @One
  dex
@One:
  lda Values,x
  cmp Least,x
  bcs @NotLess
  sta Least,x
@NotLess:
  cmp Most,x
  bcc @NotMore
  sta Most,x
@NotMore:
  rts

; -----------------------------------------------------------------------------
;   ReadSet: the paddles and their buttons, from the Paddle Helper
; -----------------------------------------------------------------------------
;   In:  Port = 0 for port A, 1 for port B
;   Out: C = 0 and PaddleX, PaddleY, Buttons; or C = 1, no answer or out of step
;        Buttons: bit 0 X's and bit 1 Y's, 1 when it is down;
;                 bits 2 and 3, 1 when paddle X and paddle Y are plugged in
;   Out of step, or after stopping partway, wait 20 ms before the next.
; -----------------------------------------------------------------------------
ReadSet:
  jsr KBDisable               ; CA2 and CB2 high, and the port let go
  jsr Ask
  sta PaddleX
  jsr Ask
  sta PaddleY
  jsr Ask
  sta Buttons
  jsr KBEnable                ; CA2 and CB2 low: the helper lets the port go
  lda Buttons
  and #$F0
  cmp #$A0                    ; The third byte always has 1010 on top
  clc
  beq @Good
  sec
@Good:
  rts

; Ask the helper for a byte: a short low on CA2 or CB2. An interrupt mustn't
; stretch the pulse past 16 us. The helper answers within 10 us, but the low
; also wakes the ACE's keyboard controller, which has 100 us to let the port go
; again. So this waits 250 cycles, as the BIOS does before it reads a joystick.
Ask:
  ldx Port
  php
  sei
  lda PulseLow,x
  sta GPIO_PCR
  lda #$EE                    ; Both high again: 6 cycles low
  sta GPIO_PCR
  plp
  lda #50
@Wait:
  dec a
  bne @Wait
  txa
  eor #1
  tax                         ; Port A is at $9401 and port B at $9400
  lda GPIO_PORTB,x
  rts

PulseLow: .byte $EC, $CE      ; CA2 low, CB2 high; CA2 high, CB2 low

; The SID's two paddle registers
ReadSid:
  lda SID_PADDLE_X
  sta SidX
  lda SID_PADDLE_Y
  sta SidY
  lda HW_PRESENT
  and #HW_SID
  sta HasSid
  rts

; -----------------------------------------------------------------------------
;   Printing
; -----------------------------------------------------------------------------
; A and X as "nnn nnn", or dashes when Y is 0
PrintPair:
  cpy #0
  beq @None
  phx
  jsr Print3
  jsr Space
  pla
  bra Print3
@None:
  lda #<Dashes
  ldy #>Dashes
  jmp PrintStr

; A as three digits
Print3:
  ldy #'0'
@Hundreds:
  cmp #100
  bcc @Tens
  sbc #100
  iny
  bra @Hundreds
@Tens:
  pha
  tya
  jsr Chrout
  pla
  ldy #'0'
@TensLoop:
  cmp #10
  bcc @Ones
  sbc #10
  iny
  bra @TensLoop
@Ones:
  pha
  tya
  jsr Chrout
  pla
  ora #'0'
  jmp Chrout

; "  X Y": a letter for each button that is down, then what isn't plugged in
PrintButtons:
  jsr Space
  ldx #0
@Next:
  jsr Space
  lda Buttons
  and Bits,x
  beq @Up
  lda Letters,x
  bra @Print
@Up:
  lda #'.'
@Print:
  jsr Chrout
  inx
  cpx #4
  bne @Next
  rts

Bits:     .byte %0001, %0010, %0100, %1000
Letters:  .byte "XYxy"

PrintPort:
  lda #<PortMsg
  ldy #>PortMsg
  jsr PrintStr
  lda Port
  clc
  adc #'A'
  jmp Chrout

Space:
  lda #' '
  jmp Chrout

Title:
  .byte $0D, $0A, "PADDLES", $0D, $0A
  .byte "P PORT  S 10000 READINGS  Q QUIT", $0D, $0A, $0D, $0A
  .byte "THE SID  HELPER   BUTTON IN", $0D, $0A
  .byte " X   Y    X   Y   X Y    X Y", $0D, $0A, $00
NoHelper: .byte "NO HELPER ANSWERS  ", $00
Dashes:   .byte "--- ---", $00
PortMsg:  .byte "PORT ", $00
Reading:  .byte "READING...", $0D, $0A, $00
BadMsg:   .byte " BAD", $0D, $0A, $00
To:       .byte " TO ", $00
RowNames: .addr RowHX, RowHY, RowSX, RowSY
RowHX:    .byte "HELPER X ", $00
RowHY:    .byte "HELPER Y ", $00
RowSX:    .byte "SID X    ", $00
RowSY:    .byte "SID Y    ", $00

Port:     .byte 0             ; 0 = A, 1 = B
Buttons:  .byte 0
HasSid:   .byte 0
Bad:      .word 0
Count:    .word 0
Values:
PaddleX:  .byte 0
PaddleY:  .byte 0
SidX:     .byte 0
SidY:     .byte 0
Least:    .res 4
Most:     .res 4

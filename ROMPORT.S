; Liest oder schreibt ein Byte am EtherNEC Adapter

			  GLOBL inb
			  GLOBL outb

rom4		EQU	$00fa0000	; ROM4 base address
rom3		EQU	$00fb0000	; ROM3 base address

			
				TEXT

; read from CP

inb:
				moveq		#$09,d2
				lsl.w		d2,d0
				move.l	#rom4,a0
				move.b	d0(a0),d0

				rts


;	write by reading from CP

outb:
				moveq		#$08,d2
				lsl.w		d2,d1
				or.b  	d0, d1
				moveq		#$01,d2
				lsl.w		d2,d1
				move.l	#rom3,a0
      	tst.b   d1(a0)
      
				rts

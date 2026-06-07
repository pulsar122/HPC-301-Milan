8086 Befehle



xchg <Quelloperand>, <Zieloperand>

xchg AX, BX ; tausche den Inhalt von AX und BX

----------------------------------------------------

mul <Quelloperand>

mov AX, Faktor1	; lade ersten Faktor
mov BX, Faktor2	; lade zweiten Faktor
mul BX		; multipliziere beide

----------------------------------------------------

xor <Zieloperand>, <Quelloperand>

xor AX, AX	; l”sche AX-Register

----------------------------------------------------

shr <Zieloperand>, <Bitanzahl>

		; Shift right
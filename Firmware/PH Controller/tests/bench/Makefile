# Builds the test program with cc65: Paddles.prg and its listing
Paddles.prg: Paddles.asm prg.cfg
	cl65 -t none -C prg.cfg -l Paddles.lst -o Paddles.prg Paddles.asm
	rm -f Paddles.o

clean:
	rm -f Paddles.prg Paddles.lst Paddles.o
.PHONY: clean

GXX      = nspire-g++
LD       = nspire-g++
GENZEHN  = genzehn

CXXFLAGS = -Wall -Wextra -marm -O3 -std=c++11 -fno-exceptions -fno-rtti
LDFLAGS  = -lm
EXE      = ChessAI
OBJS     = main.o

all: $(EXE).tns

%.o: %.cpp
	$(GXX) $(CXXFLAGS) -c $< -o $@

$(EXE).elf: $(OBJS)
	$(LD) $^ -o $@ $(LDFLAGS)

$(EXE).tns: $(EXE).elf
	$(GENZEHN) --input $^ --output $@.zehn --name "$(EXE)"
	make-prg $@.zehn $@
	rm -f $@.zehn

clean:
	rm -f $(OBJS) $(EXE).elf $(EXE).tns $(EXE).tns.zehn

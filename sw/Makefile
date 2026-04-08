# Independent Makefile for the Analog Paddle Tool
# This Makefile uses the CPCTelera environment existing in the project.

PROJNAME := paddle
# Set CPCT_PATH via environment or leave default to automatically find via locate
CPCT_PATH ?= $(shell locate cpctelera/cpctelera | head -n 1)
SRCDIR    := .
OBJDIR    := obj
DISTDIR   := dist

# Tools from CPCTelera
SDCC_BIN  := $(CPCT_PATH)/tools/sdcc-3.6.8-r9946/bin/
CPCT_CC   := $(SDCC_BIN)sdcc
CPCT_AS   := $(SDCC_BIN)sdasz80
CPCT_LD   := $(SDCC_BIN)sdcc
CPCT_H2B  := $(CPCT_PATH)/tools/hex2bin-2.0/bin/hex2bin

# Includes and Libraries
CPCT_SRC  := $(CPCT_PATH)/src
CPCT_LIB  := $(CPCT_PATH)/cpctelera.lib

# Compilation Settings
Z80CODELOC    := 0x4000
Z80CCFLAGS    := -mz80 --opt-code-size
Z80CCINCLUDE  := -I$(CPCT_SRC) -I$(SRCDIR)
Z80ASMFLAGS   := -l -o -s
Z80CCLINKARGS := -mz80 --code-loc $(Z80CODELOC) \
                 -l$(CPCT_LIB)

# Output Files
IHX := $(OBJDIR)/$(PROJNAME).ihx
BIN := $(OBJDIR)/$(PROJNAME).bin
SNA := $(DISTDIR)/$(PROJNAME).sna
DSK := $(DISTDIR)/$(PROJNAME).dsk

# Tools
CPCT_IDSK := $(CPCT_PATH)/tools/iDSK-0.13/bin/iDSK
AMSDOS_HDR := python3 amsdos_header.py

# Default Target
all: $(SNA) $(DSK)

$(OBJDIR)/paddle.rel: paddle.c
	@mkdir -p $(OBJDIR)
	$(CPCT_CC) $(Z80CCFLAGS) $(Z80CCINCLUDE) -c paddle.c -o $@

$(IHX): $(OBJDIR)/paddle.rel
	$(CPCT_LD) $(Z80CCLINKARGS) -o $@ $^

$(BIN): $(IHX)
	$(CPCT_H2B) -s 0x4000 $<

$(SNA): $(BIN)
	@mkdir -p $(DISTDIR)
	$(eval RUNADDR := 0x$(shell grep " _main " $(OBJDIR)/$(PROJNAME).map | head -n 1 | awk '{print $$1}'))
	python3 bin2sna.py $(BIN) $(SNA) 0x4000 $(RUNADDR) 0xBFFF 1

$(DSK): $(BIN)
	@mkdir -p $(DISTDIR)
	@rm -f $@
	$(CPCT_IDSK) $@ -n
	# Add the low-level C version (PADDLE.BIN)
	$(eval RUNADDR := 0x$(shell grep " _main " $(OBJDIR)/$(PROJNAME).map | head -n 1 | awk '{print $$1}'))
	$(CPCT_IDSK) $@ -i $(BIN) -t 1 -c 0x4000 -e $(RUNADDR)
	# Prepare paddle.bas with standard AMSDOS header and add it
	$(AMSDOS_HDR) add paddle.bas $(OBJDIR)/paddle.bas --type 0 --name PADDLE.BAS
	$(CPCT_IDSK) $@ -i $(OBJDIR)/paddle.bas -t 0

clean:
	rm -rf $(OBJDIR) $(DISTDIR)

.PHONY: all clean

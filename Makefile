TOOLCHAIN  := $(OO_PS4_TOOLCHAIN)
PROJDIR    := $(shell pwd)
INTDIR     := $(PROJDIR)/build
OUTPUT     := PortsStore.pkg

TITLE      := PS4 Ports Store
TITLE_ID   := PORT00001
CONTENT_ID := IV0000-$(TITLE_ID)_00-PORTSSTOREPS4000

CC         := clang++
LD         := ld.lld
CFLAGS     := -cc1 -triple x86_64-pc-freebsd12-elf -munwind-tables -I$(TOOLCHAIN)/include -I$(TOOLCHAIN)/include/c++/v1 -O2 -std=c++17
LDFLAGS    := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib \
              -lc -lc++ -lkernel -lSceSysmodule -lScePad -lSceUserService -lSceBgft -lSceAppInstUtil \
              -lSceVideoOut -lSceAudioOut -lSDL2 -lSDL2_ttf -lfreetype -lcurl -lssl -lcrypto -lz

OBJS       := $(INTDIR)/main.o

all: $(OUTPUT)

$(INTDIR):
	mkdir -p $(INTDIR)

$(INTDIR)/main.o: src/main.cpp | $(INTDIR)
	$(CC) $(CFLAGS) -o $@ -c $<

$(INTDIR)/eboot.bin: $(OBJS)
	$(LD) $(TOOLCHAIN)/lib/crt1.o $(OBJS) $(LDFLAGS) -o $(INTDIR)/homebrew.elf
	$(TOOLCHAIN)/bin/linux/create-fself -in=$(INTDIR)/homebrew.elf -out=$(INTDIR)/eboot.bin --paid 0x3800000000000011

$(INTDIR)/param.sfo:
	$(TOOLCHAIN)/bin/linux/create-sfo -in $(TOOLCHAIN)/examples/hello_world/param.sfo -out $(INTDIR)/param.sfo \
		--title "$(TITLE)" --titleid "$(TITLE_ID)" --contentid "$(CONTENT_ID)"

$(OUTPUT): $(INTDIR)/eboot.bin $(INTDIR)/param.sfo
	mkdir -p $(INTDIR)/pkg/sce_sys $(INTDIR)/pkg/assets
	cp $(INTDIR)/eboot.bin $(INTDIR)/pkg/eboot.bin
	cp $(INTDIR)/param.sfo $(INTDIR)/pkg/sce_sys/param.sfo
	cp assets/icon0.png $(INTDIR)/pkg/sce_sys/icon0.png
	cp assets/font.ttf $(INTDIR)/pkg/assets/font.ttf
	$(TOOLCHAIN)/bin/linux/PkgTool.Core pkg_makegp4 --contentid $(CONTENT_ID) $(INTDIR)/pkg $(INTDIR)/pkg/pkg.gp4
	$(TOOLCHAIN)/bin/linux/PkgTool.Core pkg_build $(INTDIR)/pkg/pkg.gp4 $(OUTPUT)

clean:
	rm -rf $(INTDIR) $(OUTPUT)

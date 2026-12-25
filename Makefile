# Fournaise - builds one .pkg per console model: make MODEL=fat|slim|pro  (or: make all3)
MODEL      ?= fat
VERSION    := 1.01
TOOLCHAIN  := $(OO_PS4_TOOLCHAIN)
BIN        := $(TOOLCHAIN)/bin/linux

ifeq ($(MODEL),pro)
  DEF := -DMODEL_PRO
  NUM := 3
  LABEL := PRO
else ifeq ($(MODEL),slim)
  DEF := -DMODEL_SLIM
  NUM := 2
  LABEL := SLIM
else
  DEF := -DMODEL_FAT
  NUM := 1
  LABEL := FAT
endif
TITLE      := Fournaise $(LABEL)
TITLE_ID   := FRNS0000$(NUM)
CONTENT_ID := IV0000-$(TITLE_ID)_00-FOURNAISE$(LABEL)$(word $(NUM),0000 000 0000)
OUT        := build/$(MODEL)
STAGE      := $(OUT)/pkgroot
LIBS       := -lc -lkernel -lc++ -lSceVideoOut -lScePad -lSceUserService -lSceSysmodule -lSceSystemService -lScePigletv2VSH -lScePrecompiledShaders
SRCS       := src/main.cpp src/app.cpp src/lang.cpp src/canvas.cpp src/stress.cpp src/report.cpp src/gfx.cpp src/swvideo.cpp src/platform_ps4.cpp
OBJS       := $(patsubst src/%.cpp,$(OUT)/%.o,$(SRCS))
CXXFLAGS   := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -Wall -Wextra -Wno-misleading-indentation \
              -fno-exceptions -fno-rtti -D_BSD_SOURCE $(DEF) -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS    := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o
SFO        := $(BIN)/PkgTool.Core sfo_setentry $(STAGE)/sce_sys/param.sfo

.PHONY: pkg all3 clean test
pkg: $(OUT)/$(CONTENT_ID).pkg
	@mkdir -p dist
	cp $(OUT)/$(CONTENT_ID).pkg dist/stresstest-$(MODEL).pkg

src/golden.h: tools/gen_golden.cpp src/stress.cpp
	clang++ -O2 -std=c++17 -pthread tools/gen_golden.cpp src/stress.cpp host/platform_host.cpp -o build/gen_golden
	build/gen_golden $@
src/font_data.h: tools/gen_font.py
	python3 tools/gen_font.py $@

$(OUT)/%.o: src/%.cpp src/golden.h src/font_data.h $(wildcard src/*.h)
	@mkdir -p $(OUT)
	clang++ $(CXXFLAGS) -std=c++17 -c -o $@ $<

$(OUT)/fournaise.elf: $(OBJS)
	ld.lld $(OBJS) -o $@ $(LDFLAGS)

$(OUT)/$(CONTENT_ID).pkg: $(OUT)/fournaise.elf tools/gen_assets.py $(wildcard assets_override/*)
	rm -rf $(STAGE) && mkdir -p $(STAGE)/sce_sys/about $(STAGE)/sce_module $(STAGE)/assets
	$(BIN)/create-fself -in=$(OUT)/fournaise.elf -out=$(OUT)/fournaise.oelf --eboot $(STAGE)/eboot.bin --paid 0x3800000000000011
	cp $(TOOLCHAIN)/samples/hello_world/sce_sys/about/right.sprx $(STAGE)/sce_sys/about/
	cp $(TOOLCHAIN)/samples/hello_world/sce_module/libc.prx $(TOOLCHAIN)/samples/hello_world/sce_module/libSceFios2.prx $(STAGE)/sce_module/
	python3 tools/gen_assets.py $(STAGE)/assets "PS4 $(LABEL)"
	mv $(STAGE)/assets/icon0.png $(STAGE)/sce_sys/icon0.png
	@if ls assets_override/*.bin >/dev/null 2>&1; then cp assets_override/*.bin $(STAGE)/assets/; fi
	$(BIN)/PkgTool.Core sfo_new $(STAGE)/sce_sys/param.sfo
	$(SFO) APP_TYPE --type Integer --maxsize 4 --value 1
	$(SFO) APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(SFO) ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(SFO) CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(SFO) CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(SFO) DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(SFO) SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(SFO) TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(SFO) TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(SFO) VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'
	cd $(STAGE) && $(BIN)/create-gp4 -out pkg.gp4 --content-id=$(CONTENT_ID) --files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png sce_module/libc.prx sce_module/libSceFios2.prx $$(ls assets/*.bin | tr '\n' ' ')"
	cd $(STAGE) && $(BIN)/PkgTool.Core pkg_build pkg.gp4 ..

all3:
	$(MAKE) pkg MODEL=fat
	$(MAKE) pkg MODEL=slim
	$(MAKE) pkg MODEL=pro

test:
	clang++ -O2 -std=c++17 -pthread -Wall -Wextra -Wno-misleading-indentation -DMODEL_SLIM src/app.cpp src/lang.cpp src/canvas.cpp src/stress.cpp src/report.cpp host/platform_host.cpp host/test_host.cpp -o build/test_host
	build/test_host

clean:
	rm -rf build/fat build/slim build/pro

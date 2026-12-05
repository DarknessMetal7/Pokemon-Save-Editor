#---------------------------------------------------------------------------------
# Pokemon Save Editor - Makefile (baseado no Makefile do devkitPro)
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# DATA is a list of directories containing data files
# INCLUDES is a list of directories containing header files
#---------------------------------------------------------------------------------
TARGET := PokemonSaveEditor
BUILD := build
# V2 (PKSM-Core): alem do nosso source/, compila o core (submodulo
# git em core/, baixado pelo checkout --recursive do Actions) e o
# memecrypto (submodulo do core). Diretorios exatamente como o
# README de reuso do core pede: "memecrypto" e "source e todos os
# seus subdiretorios". O PKSM compila o core com este mesmo esquema
# de Makefile do devkitPro (objetos com $(notdir)), entao nao ha
# colisao de nomes de arquivo entre esses diretorios.
SOURCES := source \
           core/source \
           core/source/i18n \
           core/source/personal \
           core/source/pkx \
           core/source/sav \
           core/source/utils \
           core/source/wcx \
           core/memecrypto
DATA := data
# V2 (romfs, item C2): o PKSM-Core le as tabelas Personal de
# romfs:/personal/ (ver include/PKSMCORE_CONFIG.h). O diretorio
# romfs/ e empacotado no .3dsx pelo 3dsxtool (--romfs, abaixo) e
# no .cia pelo proprio makerom, que o monta a partir do diretorio
# (RSF RomFs.RootPath em PokemonReal.rsf — ver o comentario la:
# NUNCA alimentar o makerom com romfs.bin do mkromfs3ds).
# Os arquivos personal* sao copiados para romfs/personal/ pelo
# workflow do Actions (ou por tools/populate-romfs.sh localmente)
# ANTES do make — sem eles o clone e o nivel 100 falham no 3DS.
ROMFS := romfs
# Include dirs do core: memecrypto + include E TODOS os
# subdiretorios de include/ (enums, personal, pkx, sav, utils,
# wcx) — exatamente como o 3ds/Makefile do proprio PKSM faz
# (INCLUDES, linhas 116-120). O README do core diz que bastam
# "memecrypto" e "include", mas isso esta desatualizado: varios
# .cpp do core incluem headers SEM o prefixo do subdiretorio
# (ex.: core/source/sav/Sav2.cpp:28, `#include "GameVersion.hpp"`,
# que mora em core/include/enums/GameVersion.hpp). Sem os
# subdiretorios no path, o build #15 (run 47452185642) falhou em
# Sav2.o com "fatal error: GameVersion.hpp: No such file or
# directory" — depois de compilar i18n e PK1-PK9, que so usam
# includes com prefixo ("sav/...", "pkx/...", "utils/...", "wcx/...").
# Nosso include/ vem primeiro: e la que esta o PKSMCORE_CONFIG.h
# (define _PKSMCORE_LANG_FOLDER; ver o arquivo).
INCLUDES := include \
            core/include \
            core/include/enums \
            core/include/personal \
            core/include/pkx \
            core/include/sav \
            core/include/utils \
            core/include/wcx \
            core/memecrypto

APP_TITLE := Pokemon Save Editor
APP_DESCRIPTION := Editor de saves Pokemon X/Y, ORAS, Sun/Moon
APP_AUTHOR := Darkness Metal
ICON := icon.png

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS := -g -O2 -w -mword-relocations -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += -Wno-error -Wno-format -Wno-int-conversion -Wno-misleading-indentation -Wno-unused-parameter -Wno-unused-variable
# -D_GNU_SOURCE=1: mesmo flag do 3ds/Makefile do proprio PKSM
# (CFLAGS += $(INCLUDE) -D__3DS__ -D_GNU_SOURCE=1). Ele expoe as
# funcoes POSIX da newlib, mas SOZINHO nao resolveu o erro do
# template load<T> do core (build #11, run 47448987210): o
# "getline" padrao nao e declarado no TU mesmo com o flag. O
# conserto e o _PKSMCORE_GETLINE_FUNC como "__getline" em
# include/PKSMCORE_CONFIG.h (mesmo que o PKSM faz no config dele).
CFLAGS += $(INCLUDE) -D__3DS__ -DARM11 -D_3DS -D_GNU_SOURCE=1

# V2: o core exige C++20 (concepts, std::span, ranges, etc.).
# SEM -fno-rtti/-fno-exceptions (a V1 os usava, mas nao tinha C++):
# o shim protege as chamadas ao core com try/catch, e o proprio
# README do core diz que ele so pode lancar excecao na
# descriptografia de Gen 8, que nunca usamos. Manter excecoes
# habilitadas e o comportamento seguro aqui.
CXXFLAGS := $(CFLAGS) -std=gnu++20

ASFLAGS := -g $(ARCH)

LDFLAGS = -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

# V2: citro2d/citro3d linkados — o app USA citro2d desde os sprites
# (main.c + sprite.c). ORDEM IMPORTA com libs estaticas: dependentes
# antes das dependencias (-lcitro2d -lcitro3d -lctru -lm). Com a ordem
# antiga (-lctru primeiro) o link falhava com centenas de
# "undefined reference" do libcitro2d.a/libcitro3d.a (build #23,
# run 47514828647) — o mesmo erro do Cloner no build #2. O core nao
# exige nenhuma lib alem de libctru + libm.
LIBS := -lcitro2d -lcitro3d -lctru -lm

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level
# containing include and lib
#---------------------------------------------------------------------------------
LIBDIRS := $(PORTLIBS) $(CTRULIB)

#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES_BIN := $(addsuffix .o,$(BINFILES))
export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)
export HFILES := $(addsuffix .h,$(subst .,_,$(BINFILES)))

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)
export _3DSXDEPS := $(if $(NO_SMDH),,$(OUTPUT).smdh)

ifeq ($(strip $(ICON)),)
icons := $(wildcard *.png)
ifneq (,$(findstring $(TARGET).png,$(icons)))
export APP_ICON := $(TOPDIR)/$(TARGET).png
else
ifneq (,$(findstring icon.png,$(icons)))
export APP_ICON := $(TOPDIR)/icon.png
endif
endif
else
export APP_ICON := $(TOPDIR)/$(ICON)
endif

ifeq ($(strip $(NO_SMDH)),)
export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh
endif

# V2 (romfs, item C2): mesmo padrao do Makefile do PKSM — empacota
# o diretorio romfs/ dentro do .3dsx. Sem isto, romfsInit() no app
# nao encontra romfs:/personal/ e o core nao acha as tabelas.
ifneq ($(strip $(ROMFS)),)
export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: all clean

#---------------------------------------------------------------------------------
all: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

$(BUILD):
	@mkdir -p $@

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(OUTPUT).smdh $(TARGET).elf

#---------------------------------------------------------------------------------
else

#---------------------------------------------------------------------------------
$(OUTPUT).3dsx : $(OUTPUT).elf $(_3DSXDEPS)
$(OFILES_SOURCES) : $(HFILES)
$(OUTPUT).elf : $(OFILES)
%.bin.o %_bin.h : %.bin
	@echo $(notdir $<)
	@$(bin2o)
-include $(DEPSDIR)/*.d

#---------------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------------

# Soporta compilación SIN devkitPro (arm-none-eabi-g++ + dependencias locales)
# y también compilación clásica si DEVKITARM está definido.

TARGET      := skylanders_virtual_portal
BUILD       := build
SOURCES     := source
INCLUDES    := include

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft

CFLAGS      := -g -Wall -O2 -mword-relocations -fomit-frame-pointer
CFLAGS      += -ffunction-sections $(ARCH)
CFLAGS      += -D__3DS__ -D_3DS -DARM11

CXXFLAGS    := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17
CXXFLAGS    += -D'NORETURN=__attribute__((noreturn))'

ifeq ($(strip $(DEVKITARM)),)
  $(error DEVKITARM no está definido. Usa el contenedor devkitPro/devkitarm)
endif

include $(DEVKITARM)/3ds_rules

CTRPF_DIR   ?= $(DEVKITPRO)/libctrpf
LINKSCRIPT  := $(CURDIR)/3gx.ld
THREEXTOOL  := 3gxtool

LIBDIRS_FLG := -L$(CTRULIB)/lib \
               -L$(CTRPF_DIR)/lib

EXTRA_INC   := -I$(CTRULIB)/include \
               -I$(CTRULIB)/include/3ds \
               -I$(CTRPF_DIR)/include

LDFLAGS     := -T $(LINKSCRIPT) $(ARCH) -Os
LDFLAGS     += -Wl,--gc-sections,-Map,$(TARGET).map

LIBS        := $(LIBDIRS_FLG) -lctrpf -lctru -lm

CPPFILES    := $(foreach dir,$(SOURCES),$(wildcard $(dir)/*.cpp))
OFILES      := $(patsubst %.cpp,$(BUILD)/%.o,$(notdir $(CPPFILES)))

INCLUDE     := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(EXTRA_INC)

.PHONY: all clean

all: $(TARGET).3gx

$(TARGET).3gx: $(TARGET).elf plugin.plgInfo
	$(THREEXTOOL) $(TARGET).elf plugin.plgInfo $(TARGET).3gx
	@echo "Compilado: $(TARGET).3gx"

$(TARGET).elf: $(OFILES)
	$(CXX) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(BUILD)/%.o: $(SOURCES)/%.cpp
	@mkdir -p $(BUILD)
	$(CXX) -MMD -MP $(CXXFLAGS) $(INCLUDE) -c $< -o $@

-include $(OFILES:.o=.d)

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).3gx $(TARGET).map

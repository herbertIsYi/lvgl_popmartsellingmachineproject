#
# Makefile
#
CC 				= gcc

LVGL_DIR_NAME 	?= lvgl

LVGL_DIR 		?= .

CFLAGS 			?= -O3 -g0 -I$(LVGL_DIR)/  -I/usr/include/freetype2/

LDFLAGS 		?= -lm -lSDL2  -L/usr/local/lib -lfreetype -lmosquitto


BIN 			= main
BUILD_DIR 		= ./build
BUILD_OBJ_DIR 	= $(BUILD_DIR)/obj
BUILD_BIN_DIR 	= $(BUILD_DIR)/bin

prefix 			?= /usr
bindir 			?= $(prefix)/bin

#Collect the files to compile
MAINSRC          = ./main.c 

CSRCS += $(shell find ./src -type f -name '*.c')
CSRCS += $(shell find ./picture -type f -name '*.c')
# CSRCS += $(LVGL_DIR)/lvgl/src/libs/fsdrv/lv_fs_posix.c
# CSRCS += $(LVGL_DIR)/lvgl/src/libs/libjpeg_turbo/lv_libjpeg_turbo.c
# CSRCS += $(LVGL_DIR)/lvgl/src/drivers/display/fb/lv_linux_fbdev.c

include $(LVGL_DIR)/lvgl/lvgl.mk

CSRCS 			+=$(LVGL_DIR)/mouse_cursor_icon.c 

OBJEXT 			?= .o

AOBJS 			= $(ASRCS:.S=$(OBJEXT))
COBJS 			= $(CSRCS:.c=$(OBJEXT))

MAINOBJ 		= $(MAINSRC:.c=$(OBJEXT))

SRCS 			= $(ASRCS) $(CSRCS) $(MAINSRC)
OBJS 			= $(AOBJS) $(COBJS) $(MAINOBJ)
TARGET 			= $(addprefix $(BUILD_OBJ_DIR)/, $(patsubst ./%, %, $(OBJS)))

## MAINOBJ -> OBJFILES


all: default

$(BUILD_OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "CC $<"

$(BUILD_OBJ_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "CC $<"


default: $(TARGET)
	@mkdir -p $(dir $(BUILD_BIN_DIR)/)
	$(CC) -o $(BUILD_BIN_DIR)/$(BIN) $(TARGET) $(LDFLAGS)

clean: 
	rm -rf $(BUILD_DIR)

install:
	install -d $(DESTDIR)$(bindir)
	install $(BUILD_BIN_DIR)/$(BIN) $(DESTDIR)$(bindir)

uninstall:
	$(RM) -r $(addprefix $(DESTDIR)$(bindir)/,$(BIN))

run:
	./build/bin/main
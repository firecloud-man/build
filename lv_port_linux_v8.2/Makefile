# GEC6818 / LVGL Linux framebuffer project Makefile
# 用法示例：
#   make
#   make CROSS_COMPILE=
#   make TOOLCHAIN_DIR=/opt/arm-linux_gcc-5.4.0/usr
#   make NFS_DIR=/home/hans/nfs_shared deploy

SHELL := /bin/sh
.DEFAULT_GOAL := all

PROJECT_ROOT := $(abspath $(dir $(lastword $(MAKEFILE_LIST))))

TARGET_NAME  ?= main
LIB_NAME     ?= liblvgl_app.so
BUILD_DIR    ?= $(PROJECT_ROOT)/build
OBJ_DIR      ?= $(BUILD_DIR)/obj
TARGET       := $(BUILD_DIR)/$(TARGET_NAME)
LIB_TARGET   := $(BUILD_DIR)/$(LIB_NAME)


TOOLCHAIN_DIR ?=
CROSS_COMPILE ?= arm-linux-
TOOLCHAIN_BIN := $(if $(TOOLCHAIN_DIR),$(TOOLCHAIN_DIR)/bin/,)

CC     := $(TOOLCHAIN_BIN)$(CROSS_COMPILE)gcc
STRIP  := $(TOOLCHAIN_BIN)$(CROSS_COMPILE)strip

SYSROOT ?=
NFS_DIR ?=
V ?= 0

COMMON_DEFS := -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE
COMMON_INCS := \
	-I$(PROJECT_ROOT) \
	-I$(PROJECT_ROOT)/.. \
	-I$(PROJECT_ROOT)/lvgl \
	-I$(PROJECT_ROOT)/lvgl/examples \
	-I$(PROJECT_ROOT)/lvgl/demos \
    -I$(PROJECT_ROOT)/lv_drivers \
    -I$(PROJECT_ROOT)/my_project2/ui_files \
    -I$(PROJECT_ROOT)/my_project2/my_network/client \
    -I$(PROJECT_ROOT)/lv_lib_100ask-release-v8.x \
    -I$(PROJECT_ROOT)/lv_lib_100ask-release-v8.x/src \
    -I$(PROJECT_ROOT)/lvgl/src/extra/libs/freetype \
    -I$(PROJECT_ROOT)/freetype-2.10.4/include




WARN_FLAGS   ?= -Wall -Wextra
OPT_FLAGS    ?= -O2
DEBUG_FLAGS  ?= -g
STD_FLAGS    ?= -std=gnu11
THREAD_FLAGS ?= -pthread

EXTRA_CPPFLAGS ?=
EXTRA_CFLAGS   ?=
EXTRA_LDFLAGS  ?=
EXTRA_LDLIBS   ?= -lfreetype

ifneq ($(strip $(SYSROOT)),)
SYSROOT_FLAGS := --sysroot=$(SYSROOT)
endif

CPPFLAGS += $(COMMON_DEFS) $(COMMON_INCS) $(SYSROOT_FLAGS) $(EXTRA_CPPFLAGS)
CFLAGS   += $(STD_FLAGS) $(WARN_FLAGS) $(OPT_FLAGS) $(DEBUG_FLAGS) $(THREAD_FLAGS) -fPIC -MMD -MP $(EXTRA_CFLAGS)
LDFLAGS  += $(SYSROOT_FLAGS) -rdynamic $(THREAD_FLAGS) $(EXTRA_LDFLAGS) -L/home/dante/freetype_tmp/lib

LDLIBS   += -lm $(EXTRA_LDLIBS)

APP_SRCS      := $(shell cd $(PROJECT_ROOT) && find my_project2/ui_files -type f -name '*.c' | LC_ALL=C sort)
NETWORK_SRCS  := my_project2/my_network/server/thread_pool.c \
                 my_project2/my_network/client/client.c
IME_SRCS      := $(shell cd $(PROJECT_ROOT) && find lv_lib_100ask-release-v8.x/src -type f -name '*.c' | LC_ALL=C sort)
LVGL_SRC_SRCS := $(shell cd $(PROJECT_ROOT) && find lvgl/src -type f -name '*.c' | LC_ALL=C sort)

LVGL_EX_SRCS  := $(shell cd $(PROJECT_ROOT) && find lvgl/examples -type f -name '*.c' | LC_ALL=C sort)
LVGL_DEMO_SRCS:= $(shell cd $(PROJECT_ROOT) && find lvgl/demos -type f -name '*.c' | LC_ALL=C sort)
DRV_SRCS      := $(shell cd $(PROJECT_ROOT) && find lv_drivers -type f -name '*.c' | LC_ALL=C sort)

SRCS := \
    ../cJSON.c \
    main.c \
    $(APP_SRCS) \
    $(NETWORK_SRCS) \
    $(IME_SRCS) \
    $(LVGL_SRC_SRCS) \
    $(LVGL_EX_SRCS) \
    $(LVGL_DEMO_SRCS) \
    $(DRV_SRCS)


OBJS := $(patsubst %.c,$(OBJ_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

# 为动态库过滤掉 main.o
LIB_OBJS := $(filter-out $(OBJ_DIR)/main.o, $(OBJS))

ifeq ($(V),0)
Q := @
else
Q :=
endif

.PHONY: all build lib clean distclean rebuild run deploy strip help print-config

all: build

build: $(TARGET)

lib: $(LIB_TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	@echo [LD] $@
	$(Q)$(CC) $(OBJS) $(LDFLAGS) $(LDLIBS) -o $@

$(LIB_TARGET): $(LIB_OBJS)
	@mkdir -p $(dir $@)
	@echo [LIB] $@
	$(Q)$(CC) -shared $(LIB_OBJS) $(LDFLAGS) $(LDLIBS) -o $@


$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	@echo [CC] $<
	$(Q)$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	@echo [RUN] $(TARGET)
	$(Q)$(TARGET)

strip: $(TARGET)
	@echo [STRIP] $(TARGET)
	$(Q)$(STRIP) $(TARGET)

deploy: $(TARGET)
	@test -n "$(strip $(NFS_DIR))" || { echo "请传入 NFS_DIR，例如：make NFS_DIR=/home/hans/nfs_shared deploy"; exit 1; }
	@mkdir -p $(NFS_DIR)
	@echo [CP] $(TARGET) -> $(NFS_DIR)/$(TARGET_NAME)
	$(Q)cp $(TARGET) $(NFS_DIR)/$(TARGET_NAME)

clean:
	@echo [CLEAN] $(OBJ_DIR)
	$(Q)rm -rf $(OBJ_DIR)

distclean: clean
	@echo [CLEAN] $(TARGET) $(LIB_TARGET)
	$(Q)rm -f $(TARGET) $(LIB_TARGET)

rebuild: distclean all

print-config:
	@echo PROJECT_ROOT=$(PROJECT_ROOT)
	@echo TARGET=$(TARGET)
	@echo LIB_TARGET=$(LIB_TARGET)
	@echo CC=$(CC)
	@echo SYSROOT=$(SYSROOT)
	@echo NFS_DIR=$(NFS_DIR)
	@echo SOURCE_COUNT=$(words $(SRCS))

help:
	@echo "可用目标："
	@echo "  make build / make all    编译生成可执行文件 $(TARGET)"
	@echo "  make lib                 编译生成动态库文件 $(LIB_TARGET)"
	@echo "  make clean               清理目标文件"
	@echo "  make distclean           连同可执行文件和库文件一起清理"
	@echo "  make rebuild             全量重编"

	@echo "  make run                 直接运行（仅本机原生编译时适用）"
	@echo "  make strip               精简可执行文件体积"
	@echo "  make print-config        打印当前编译配置"
	@echo "  make NFS_DIR=... deploy  拷贝到 NFS 目录"
	@echo ""
	@echo "常用变量："
	@echo "  CROSS_COMPILE=arm-linux-"
	@echo "  TOOLCHAIN_DIR=/opt/arm-linux_gcc-5.4.0/usr"
	@echo "  SYSROOT=/path/to/sysroot"
	@echo "  V=1                      显示完整命令"
	@echo "  EXTRA_CFLAGS=...         追加编译参数"
	@echo "  EXTRA_LDFLAGS=...        追加链接参数"

-include $(DEPS)

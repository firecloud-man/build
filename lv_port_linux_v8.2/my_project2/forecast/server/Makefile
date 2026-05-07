#
# 服务端 Makefile (阶段二 - 难度一)
# 运行环境：Ubuntu 虚拟机 (本地编译)
#

CC = gcc
CFLAGS = -Wall -g
LDFLAGS = -lpthread
TARGET = server

# 源文件
SRCS = server.c
# 目标对象
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) -o $@ $^ $(LDFLAGS)
	@echo "-----------------------------------"
	@echo "编译成功! 执行 ./server 启动服务端"
	@echo "-----------------------------------"

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
	@echo "清理完毕"

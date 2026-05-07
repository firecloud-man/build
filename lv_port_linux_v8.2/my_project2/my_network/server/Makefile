# 编译器设置
CC = gcc
CFLAGS = -Wall -Wextra -g -I. -I../../ui_files/inc -I../../../../ -I../..

# 目标文件
TARGET = server_app

# 源文件列表
SRCS = main.c \
       server.c \
       thread_pool.c \
       ../../../../cJSON.c \
       ../../ui_files/src/time_weather_client.c \
       ../../ui_files/src/appointment_catalog.c \
       ../../ui_files/src/store_appointment.c \
       ../../ui_files/src/export_appointment.c \
       ../../ui_files/src/import_appointment.c



# 对象文件
OBJS = $(SRCS:.c=.o)

# 链接选项
LDFLAGS = -lpthread -lm

# 默认目标
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) $(LDFLAGS)

# 编译规则
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 清理规则
clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean

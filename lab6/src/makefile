CC = gcc
CFLAGS = -Wall -Wextra -lpthread
TARGETS = client server
OBJS = common.o

all: $(TARGETS)

client: client.c $(OBJS)
	$(CC) $(CFLAGS) -o client client.c $(OBJS)

server: server.c $(OBJS)
	$(CC) $(CFLAGS) -o server server.c $(OBJS)

# Правило сборки объектного файла библиотеки
common.o: common.c common.h
	$(CC) $(CFLAGS) -c common.c

clean:
	rm -f $(TARGETS) $(OBJS)
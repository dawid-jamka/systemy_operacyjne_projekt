CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -g

TARGETS = museum director cashier technician visitor
COMMON_OBJS = ipc.o logger.o

all: $(TARGETS)

museum: main.c $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

director: director.c $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

cashier: cashier.c $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

technician: technician.c $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

visitor: visitor.c $(COMMON_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TARGETS) *.o museum_report.txt
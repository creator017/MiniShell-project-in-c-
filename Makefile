CC = gcc
CFLAGS = -Wall -Wextra
OBJS = main.o input.o execute.o builtins.o jobs.o signals.o

msh: $(OBJS)
	$(CC) $(CFLAGS) -o msh $(OBJS)

%.o: %.c msh.h
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f $(OBJS) msh

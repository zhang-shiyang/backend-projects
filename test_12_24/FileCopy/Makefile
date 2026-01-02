.PHONY:all
all:read_pipe write_pipe
read_pipe:read_pipe.c
	gcc -o $@ $^ -std=c99
write_pipe:write_pipe.c
	gcc -o $@ $^ -std=c99

.PHONY:clean
clean:	
	rm -rf read_pipe write_pipe FIFO 

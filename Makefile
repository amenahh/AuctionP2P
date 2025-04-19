SRC = src/struct_mess.c src/auction.c src/messages.c
EXEC = auction

all: $(EXEC)

$(EXEC): $(SRC)
	gcc -Wall -g -o $(EXEC) $(SRC) 

clean:
	rm -f $(EXEC)

run: 
	./$(EXEC)

.PHONY: all clean 
SRC = src/struct_mess.c src/auction.c src/messages.c
EXEC = auction

all: $(EXEC)

$(EXEC): $(SRC)
	gcc -Wall -g -o $(EXEC) $(SRC) 

clean:
	rm -f $(EXEC)

run: 
	./$(EXEC)

testS : 
	gcc -Wall -g -o serveur src/struct_mess.c src/messages.c src/serveur.c

testC :
	gcc -Wall -g -o client src/struct_mess.c src/messages.c src/client.c

.PHONY: all clean 
CC = gcc
CFLAGS = -Wall -Wextra

all: server client

common.o: common.c common.h 
	$(CC) $(CFLAGS) -c common.c -o common.o 

# -с компиляция без линковки , великий компилятор не будет искать main 

libcommon.a: common.o 
	ar rcs libcommon.a common.o 

# ar - статическая библиотека из .o файлов 
# r - добавить файлы 
# c - создать архив 
# s - добавить индексы символов внутри архива 

server: server.c common.h libcommon.a
	$(CC) $(CFLAGS) server.c -o server -L. -lcommon -pthread 

# -L поиск библиотек в текущей папке " . "
# -lcommon - подключение блиблиотеки lcomon 


client: client.c common.h libcommon.a
	$(CC) $(CFLAGS) client.c -o client -L. -lcommon

clean:
	rm -f server client common.o libcommon.a 

..PHONY: all clean 

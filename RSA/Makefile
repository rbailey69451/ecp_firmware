all:

	gcc -c src/bigd.c src/bigdigits.c src/main.c
	gcc -o phoenixTestApp.exe bigd.o bigdigits.o main.o -lpthread
	
clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean

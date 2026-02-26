CC=gcc
CFLAGS=-I.

client: client.c request.c helper.c buffer.c parson.c user/user.c movie/movie.c collection/collection.c admin/admin.c
	$(CC) -o client client.c request.c helper.c buffer.c parson.c user/user.c movie/movie.c collection/collection.c admin/admin.c -Wall

run: client
	./client

clean:
	rm -f *.o client

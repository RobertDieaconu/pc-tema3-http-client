#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "request.h"
#include "parson.h"
#include "user/user.h"
#include "movie/movie.h"
#include "collection/collection.h"

char *host = "63.32.125.183";
int port = 8081;
int is_logged = 0;
char cookie[1024] = "";
char cookie_user[1024] = "";
char jwt_token[1024] = "";
int ok = 1;


int main(int argc, char *argv[])
{
    while (1)
    {
        char *command = (char *)malloc(256 * sizeof(char));
        if (scanf(" %[^\n]", command) == EOF)
        {
            free(command);
            break;
        }
        else if (strcmp(command, "login_admin") == 0)
        {
            login_admin();
        }
        else if (strcmp(command, "add_user") == 0)
        {
            add_user();
        }
        else if (strcmp(command, "get_users") == 0)
        {
            get_users();
        }
        else if (strcmp(command, "delete_user") == 0)
        {
            delete_user();
        }
        else if (strcmp(command, "logout_admin") == 0)
        {
            logout_admin();
        }
        else if (strcmp(command, "login") == 0)
        {
            login();
        }
        else if (strcmp(command, "get_access") == 0)
        {
            get_access();
        }
        else if (strcmp(command, "get_movies") == 0)
        {
            get_movies();
        }
        else if (strcmp(command, "get_movie") == 0)
        {
            get_movie();
        }
        else if (strcmp(command, "add_movie") == 0)
        {
            add_movie();
        }
        else if (strcmp(command, "delete_movie") == 0)
        {
            delete_movie();
        }
        else if (strcmp(command, "update_movie") == 0)
        {
            update_movie();
        }
        else if (strcmp(command, "get_collections") == 0)
        {
            get_collections();
        }
        else if (strcmp(command, "get_collection") == 0)
        {
            get_collection();
        }
        else if (strcmp(command, "add_collection") == 0) 
        {
            add_collection();
        }
        else if (strcmp(command, "delete_collection") == 0)
        {
            delete_collection();
        }
        else if (strcmp(command, "add_movie_to_collection") == 0)
        {
            add_movie_to_collection();
        }
        else if (strcmp(command, "delete_movie_from_collection") == 0)
        {
            delete_movie_from_collection();
        }
        else if (strcmp(command, "logout") == 0)
        {
            logout();
        }
        else if (strcmp(command, "exit") == 0)
        {
            free(command);
            exit(0);
        }
        free(command);
    }

    return 0;
}
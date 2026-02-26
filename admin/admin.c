#include "../helper.h"
#include "../request.h"
#include "../parson.h"
#include "../user/user.h"
#include <stdio.h>      /* printf, sprintf */
#include <stdlib.h>     /* exit, atoi, malloc, free */
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>

extern char *host;
extern int port;
extern int is_logged;
extern char cookie[1024];
extern char cookie_user[1024];
extern char jwt_token[1024];
extern int ok;

void login_admin()
{
    if (is_logged == 1)
    {
        printf("ERROR: Already logged in as admin\n");
        return;
    }
    char *message;
    char *response;
    int sockfd;
    char *username = (char *)malloc(200 * sizeof(char));
    char *password = (char *)malloc(200 * sizeof(char));
    printf("username=");
    scanf(" %[^\n]", username);
    printf("password=");
    scanf(" %[^\n]", password);
    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char payload[256];
    sprintf(payload, "{\"username\":\"%s\",\"password\":\"%s\"}", username, password);
    char *body_data[1];
    body_data[0] = payload;
    message = compute_post_request(host, "/api/v1/tema/admin/login", "application/json", body_data, 1, NULL, 0);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    if (strstr(response, "200 OK") != NULL)
    {
        printf("SUCCESS: Admin autentificat cu succes\n");
        char *cookie_start = strstr(response, "Set-Cookie: ");
        if (cookie_start != NULL)
        {
            cookie_start += strlen("Set-Cookie: ");
            char *cookie_end = strstr(cookie_start, ";");
            if (cookie_end != NULL)
            {
                size_t cookie_length = cookie_end - cookie_start;
                strncpy(cookie, cookie_start, cookie_length);
                cookie[cookie_length] = '\0';
                is_logged = 1;
            }
        }
    }
    else
    {
        printf("ERROR: \n");
    }

    free(message);
    free(response);
    free(username);
    free(password);
    close_connection(sockfd);
}

void logout_admin()
{
    if (!is_logged)
    {
        printf("FAIL: Must be logged in as admin\n");
        return;
    }

    char *message;
    char *response;
    int sockfd;
    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char *cookies[1];
    cookies[0] = cookie;

    message = compute_get_request(host, "/api/v1/tema/admin/logout", NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 204)
    {
        printf("SUCCESS\n");
        is_logged = 0;
        memset(cookie, 0, strlen(cookie));
    }
    else
    {
        printf("FAIL: Could not log out (status %d).\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

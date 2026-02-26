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

void add_user()
{
    if (!is_logged)
    {
        printf("Must be logged in as admin");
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
    char *cookies[1];
    cookies[0] = cookie;
    message = compute_post_request(host, "/api/v1/tema/admin/users", "application/json", body_data, 1, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);
    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 201 || status_code == 200)
    {
        printf("SUCCES : Utilizator adaugat cu success\n");
    }
    else if (status_code == 400)
    {
        printf("ERROR: Bad Request\n");
    }
    else if (status_code == 409)
    {
        printf("ERROR: Conflict\n");
    }
    else
    {
        printf("ERROR:\n");
    }

    free(message);
    free(response);
    free(username);
    free(password);
    close_connection(sockfd);
}

void get_users()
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
    message = compute_get_request(host, "/api/v1/tema/admin/users", NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);
    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);
    if (status_code >= 200 && status_code < 300)
    {
        char *json_start = strstr(response, "{");
        if (json_start == NULL)
        {
            printf("Nu s-a găsit un obiect JSON în răspuns.\n");
            free(message);
            free(response);
            close_connection(sockfd);
            return;
        }

        JSON_Value *root_value = json_parse_string(json_start);
        if (root_value == NULL)
        {
            printf("Eroare la parsarea JSON-ului.\n");
            free(message);
            free(response);
            close_connection(sockfd);
            return;
        }
        printf("SUCCES\n");

        JSON_Object *root_object = json_value_get_object(root_value);
        JSON_Array *users = json_object_get_array(root_object, "users");

        size_t count = json_array_get_count(users);
        for (int i = 0; i < count; i++)
        {
            JSON_Object *user = json_array_get_object(users, i);
            const char *username = json_object_get_string(user, "username");
            const char *password = json_object_get_string(user, "password");
            printf("#%d %s:%s\n", i + 1, username, password);
        }

        json_value_free(root_value);
    }
    else
    {
        printf("FAIL (status code: %d)\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

void delete_user()
{
    if (!is_logged)
    {
        printf("Must be logged in as admin\n");
        return;
    }
    char *message;
    char *response;
    int sockfd;
    char *username = (char *)malloc(200 * sizeof(char));
    printf("username=");
    scanf(" %[^\n]", username);
    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char url[256];
    sprintf(url, "/api/v1/tema/admin/users/%s", username);
    char *cookies[1];
    cookies[0] = cookie;
    message = compute_delete_request(host, url, NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 204)
    {
        printf("SUCCESS\n");
    }
    else if (status_code == 404)
    {
        printf("FAIL: Username '%s' invalid sau inexistent.\n", username);
    }
    else
    {
        printf("FAIL: Cod de status neașteptat (%d).\n", status_code);
    }

    free(message);
    free(response);
    free(username);
    close_connection(sockfd);
}

void login()
{

    char *message;
    char *response;
    int sockfd;
    char *username = (char *)malloc(200 * sizeof(char));
    char *password = (char *)malloc(200 * sizeof(char));
    char *admin_username = (char *)malloc(200 * sizeof(char));
    printf("admin_username=");
    scanf(" %[^\n]", admin_username);
    printf("username=");
    scanf(" %[^\n]", username);
    printf("password=");
    scanf(" %[^\n]", password);
    if (cookie_user[0] != '\0')
    {
        printf("FAIL: User already logged in\n");
        return;
    }
    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char payload[256];
    sprintf(payload,"{\"admin_username\":\"%s\",\"username\":\"%s\",\"password\":\"%s\"}", admin_username, username, password);
    char *body_data[1];
    body_data[0] = payload;
    message = compute_post_request(host, "/api/v1/tema/user/login", "application/json", body_data, 1, NULL, 0);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code >= 200 && status_code < 300)
    {
        printf("SUCCESS\n");
        char *cookie_start = strstr(response, "Set-Cookie: ");
        if (cookie_start != NULL)
        {
            cookie_start += strlen("Set-Cookie: ");
            char *cookie_end = strstr(cookie_start, ";");
            if (cookie_end != NULL)
            {
                size_t cookie_length = cookie_end - cookie_start;
                strncpy(cookie_user, cookie_start, cookie_length);
                cookie_user[cookie_length] = '\0';
            }
        }
    }
    else if (status_code == 400 || status_code == 401)
    {
        printf("FAIL: Credențialele nu se potrivesc sau reautentificare necesară.\n");
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

void logout()
{
    if (cookie_user[0] == '\0')
    {
        printf("ERROR: Neautentificat.\n");
        return;
    }

    char *message;
    char *response;
    int sockfd;
    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char *cookies[1];
    cookies[0] = cookie_user;

    message = compute_get_request(host, "/api/v1/tema/user/logout", NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 204)
    {
        printf("SUCCESS: Utilizator delogat\n");
        memset(cookie_user, 0, sizeof(cookie_user));
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

void get_access()
{
    if (cookie_user[0] == '\0')
    {
        printf("FAIL: Trebuie să fiți autentificat ca user.\n");
        return;
    }

    char *message;
    char *response;
    int sockfd;

    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char *cookies[1];
    cookies[0] = cookie_user;
    message = compute_get_request(host, "/api/v1/tema/library/access", NULL, cookies, 1);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200)
    {
        char *json_start = strstr(response, "{");
        if (json_start)
        {
            JSON_Value *root_value = json_parse_string(json_start);
            if (root_value)
            {
                JSON_Object *root_object = json_value_get_object(root_value);
                const char *token = json_object_get_string(root_object, "token");
                if (token)
                {
                    strncpy(jwt_token, token, sizeof(jwt_token) - 1);
                    jwt_token[sizeof(jwt_token) - 1] = '\0';
                    printf("SUCCESS: Token JWT primit\n");
                }
                else
                {
                    printf("SUCCESS: Token JWT primit, dar nu a putut fi extras.\n");
                }
                json_value_free(root_value);
            }
            else
            {
                printf("SUCCESS: Token JWT primit (nu s-a putut parsa JSON-ul).\n");
            }
        }
        else
        {
            printf("SUCCESS: Token JWT primit (nu s-a găsit JSON).\n");
        }
    }
    else if (status_code == 401)
    {
        printf("FAIL: Neautentificat.\n");
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}
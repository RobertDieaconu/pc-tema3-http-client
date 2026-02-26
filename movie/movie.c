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

void get_movies()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    char *response;
    int sockfd;

    sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char *message = compute_get_request_with_headers(
        host,
        "/api/v1/tema/library/movies",
        NULL,
        headers, 1,
        NULL, 0);
    send_to_server(sockfd, message);
    response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200)
    {
        char *json_start = strstr(response, "[");
        if (json_start)
        {
            JSON_Value *root_value = json_parse_string(json_start);
            if (root_value)
            {
                JSON_Array *movies = json_value_get_array(root_value);
                size_t count = json_array_get_count(movies);
                printf("SUCCESS: Lista filmelor\n");
                for (size_t i = 0; i < count; i++)
                {
                    JSON_Object *movie = json_array_get_object(movies, i);
                    int id = (int)json_object_get_number(movie, "id");
                    const char *title = json_object_get_string(movie, "title");
                    printf("#%d %s\n", id, title ? title : "(fără titlu)");
                }
                json_value_free(root_value);
            }
            else
            {
                printf("SUCCESS: Lista filmelor (nu s-a putut parsa JSON-ul)\n");
            }
        }
        else
        {
            printf("SUCCESS: Lista filmelor (nu s-a găsit JSON)\n");
        }
    }
    else if (status_code == 403)
    {
        printf("FAIL: Fără acces library.\n");
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

void get_movie()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int movie_id;
    printf("id=");
    scanf("%d", &movie_id);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", movie_id);

    char *message = compute_get_request_with_headers(
        host,
        url,
        NULL,
        headers, 1,
        NULL, 0);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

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
                JSON_Object *movie = json_value_get_object(root_value);
                int id = (int)json_object_get_number(movie, "id");
                const char *title = json_object_get_string(movie, "title");
                int year = (int)json_object_get_number(movie, "year");
                const char *description = json_object_get_string(movie, "description");
                const char *rating = json_object_get_string(movie, "rating");
                printf("SUCCESS: Detalii film\n");
                printf("id: %d\n", id);
                printf("title: %s\n", title ? title : "");
                printf("year: %d\n", year);
                printf("description: %s\n", description ? description : "");
                printf("rating: %s\n", rating ? rating : "");
                json_value_free(root_value);
            }
            else
            {
                printf("SUCCESS: Detalii film (nu s-a putut parsa JSON-ul)\n");
            }
        }
        else
        {
            printf("SUCCESS: Detalii film (nu s-a găsit JSON)\n");
        }
    }
    else if (status_code == 404)
    {
        printf("FAIL: ID invalid.\n");
    }
    else if (status_code == 403)
    {
        printf("FAIL: Fără acces library.\n");
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

void add_movie()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    char title[256], description[512];
    int year;
    float rating;

    printf("title=");
    scanf(" %[^\n]", title);
    printf("year=");
    scanf("%d", &year);
    printf("description=");
    scanf(" %[^\n]", description);
    printf("rating=");
    scanf("%f", &rating);
    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char payload[1024];
    snprintf(payload, sizeof(payload),
             "{\"title\":\"%s\",\"year\":%d,\"description\":\"%s\",\"rating\":%.1f}",
             title, year, description, rating);
    printf("DEBUG: payload=%s\n", payload);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char *body_data[1];
    body_data[0] = payload;

    char *message = compute_post_request_with_headers(
        host,
        "/api/v1/tema/library/movies",
        "application/json",
        body_data, 1,
        headers, 1,
        NULL, 0);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 201)
    {
        printf("SUCCESS: Film adăugat\n");
    }
    else if (status_code == 403)
    {
        printf("ERROR: Fără acces library.\n");
    }
    else if (status_code == 400)
    {
        printf("ERROR: Date invalide/incomplete.\n");
    }
    else
    {
        printf("ERROR: Cod de status neașteptat: %d\n", status_code);
    }
    free(response);
    close_connection(sockfd);
}

void delete_movie()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int movie_id;
    printf("id=");
    scanf("%d", &movie_id);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/movies/%d", movie_id);

    char *message = compute_delete_request_with_headers(
        host,
        url,
        NULL,
        headers, 1,
        NULL, 0);

    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 204)
    {
        printf("SUCCESS: Film șters cu succes\n");
    }
    else if (status_code == 403)
    {
        printf("ERROR: Fără acces library.\n");
    }
    else if (status_code == 404)
    {
        printf("ERROR: ID invalid.\n");
    }
    else
    {
        printf("ERROR: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

void update_movie()


{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }
    int movie_id;
    char title[256], description[512];
    int year;
    float rating;

    printf("id=");
    scanf("%d", &movie_id);
    printf("title=");
    scanf(" %[^\n]", title);
    printf("year=");
    scanf("%d", &year);
    printf("description=");
    scanf(" %[^\n]", description);
    printf("rating=");
    scanf("%f", &rating);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char payload[1024];
    snprintf(payload, sizeof(payload),
             "{\"title\":\"%s\",\"year\":%d,\"description\":\"%s\",\"rating\":%.1f}",
             title, year, description, rating);

    char message[2048];
    snprintf(message, sizeof(message),
             "PUT /api/v1/tema/library/movies/%d HTTP/1.1\r\n"
             "Host: %s\r\n"
             "Authorization: Bearer %s\r\n"
             "Content-Type: application/json\r\n"
             "Content-Length: %zu\r\n"
             "Connection: close\r\n"
             "\r\n"
             "%s",
             movie_id, host, jwt_token, strlen(payload), payload);

    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200)
    {
        printf("SUCCESS: Film actualizat\n");
    }
    else if (status_code == 403)
    {
        printf("ERROR: Fără acces library.\n");
    }
    else if (status_code == 404)
    {
        printf("ERROR: ID invalid.\n");
    }
    else if (status_code == 400)
    {
        printf("ERROR: Date invalide/incomplete.\n");
    }
    else
    {
        printf("ERROR: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

void add_movie_to_collection_with_param(int collection_id, int movie_id)
{
    if (jwt_token[0] == '\0')
    {
        printf("ERROR: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies", collection_id);

    char payload[128];
    snprintf(payload, sizeof(payload), "{\"id\":%d}", movie_id);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char *body_data[1];
    body_data[0] = payload;

    char *message = compute_post_request_with_headers(
        host,
        url,
        "application/json",
        body_data, 1,
        headers, 1,
        NULL, 0);

    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);
    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 201)
    {
        printf("SUCCESS: Film adăugat în colecție\n");
    }

    else if (!response || strstr(response, "404 Not Found") || strstr(response, "error"))
    {
        ok = 0;
        printf("ERROR: Nu s-a putut adăuga filmul %d la colecție.\n", movie_id);
        free(response);
        free(message);
        close_connection(sockfd);
        return;
    }
    else if (status_code == 400)
    {
        printf("ERROR: Date invalide/incomplete.\n");
    }
    else
    {
        printf("ERROR: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

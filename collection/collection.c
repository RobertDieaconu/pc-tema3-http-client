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

void get_collections()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char *message = compute_get_request_with_headers(
        host,
        "/api/v1/tema/library/collections",
        NULL,
        headers, 1,
        NULL, 0);

    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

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
                JSON_Array *collections = json_value_get_array(root_value);
                size_t count = json_array_get_count(collections);
                printf("SUCCESS: Lista colecțiilor\n");
                for (size_t i = 0; i < count; i++)
                {
                    JSON_Object *collection = json_array_get_object(collections, i);
                    int id = (int)json_object_get_number(collection, "id");
                    const char *title = json_object_get_string(collection, "title");
                    const char *owner = json_object_get_string(collection, "owner");
                    printf("#%d: %s\n", id, title ? title : "(fără titlu)");
                }
                json_value_free(root_value);
            }
            else
            {
                printf("SUCCESS: Lista colecțiilor (nu s-a putut parsa JSON-ul)\n");
            }
        }
        else
        {
            printf("SUCCESS: Lista colecțiilor (nu s-a găsit JSON)\n");
        }
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

void get_collection()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int collection_id;
    printf("id=");
    scanf("%d", &collection_id);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", collection_id);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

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
                JSON_Object *collection = json_value_get_object(root_value);
                const char *title = json_object_get_string(collection, "title");
                const char *owner = json_object_get_string(collection, "owner");
                printf("SUCCESS: Detalii colecție\n");
                printf("title: %s\n", title ? title : "(fără titlu)", title);
                printf("owner: %s\n", owner ? owner : "(necunoscut)", owner);

                JSON_Array *movies = json_object_get_array(collection, "movies");
                size_t count = json_array_get_count(movies);
                for (size_t i = 0; i < count; i++)
                {
                    JSON_Object *movie = json_array_get_object(movies, i);
                    int id = (int)json_object_get_number(movie, "id");
                    const char *title = json_object_get_string(movie, "title");
                    printf("#%d: %s\n", id, title ? title : "(fără titlu)");
                }
                json_value_free(root_value);
            }
            else
            {
                printf("SUCCESS: Detalii colecție (nu s-a putut parsa JSON-ul)\n");
            }
        }
        else
        {
            printf("SUCCESS: Detalii colecție (nu s-a găsit JSON)\n");
        }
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

void add_collection()
{
    if (jwt_token[0] == '\0')
    {
        printf("ERROR: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    char title[256];
    int num_movies;
    int movie_ids[100];
    printf("title=");
    scanf(" %[^\n]", title);
    printf("num_movies=");
    scanf("%d", &num_movies);

    for (int i = 0; i < num_movies; i++)
    {
        printf("movie_id[%d]=", i);
        scanf("%d", &movie_ids[i]);
    }

    char movies_json[1024] = "";
    strcat(movies_json, "\"movies\":[");
    for (int i = 0; i < num_movies; i++)
    {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", movie_ids[i]);
        strcat(movies_json, buf);
        if (i < num_movies - 1)
        {
            strcat(movies_json, ",");
        }
    }
    strcat(movies_json, "]");

    char payload[2048];
    snprintf(payload, sizeof(payload),
             "{\"title\":\"%s\",%s}", title, movies_json);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

    char *body_data[1];
    body_data[0] = payload;

    char *message = compute_post_request_with_headers(
        host,
        "/api/v1/tema/library/collections",
        "application/json",
        body_data, 1,
        headers, 1,
        NULL, 0);
    send_to_server(sockfd, message);
    char *response = receive_from_server(sockfd);

    if (!response)
    {
        printf("ERROR: Nu s-a primit niciun răspuns.\n");
        free(message);
        close_connection(sockfd);
        return;
    }

    int status_code = 0;
    sscanf(response, "HTTP/1.%*d %d", &status_code);

    if (status_code == 200 || status_code == 201)
    {

        char *json_start = strstr(response, "{");
        if (json_start)
        {
            JSON_Value *root_value = json_parse_string(json_start);
            if (root_value)
            {
                JSON_Object *root_obj = json_value_get_object(root_value);
                int collection_id = (int)json_object_get_number(root_obj, "id");

                for (int i = 0; i < num_movies; i++)
                {
                    add_movie_to_collection_with_param(collection_id, movie_ids[i]);
                    if (ok == 0)
                    {
                        return;
                    }
                }

                json_value_free(root_value);
            }
        }
        printf("SUCCESS: Colecție adăugată\n");
    }
    else
    {
        printf("ERROR: Cod de status neașteptat: %d\n", status_code);
    }

    free(message);
    free(response);
    close_connection(sockfd);
}

void delete_collection()
{
    if (jwt_token[0] == '\0')
    {
        printf("ERROR: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int collection_id;
    printf("id=");
    scanf("%d", &collection_id);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);
    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d", collection_id);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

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
        printf("SUCCESS: Colecție ștearsă\n");
    }
    else if (status_code == 403)
    {
        if (strstr(response, "owner") != NULL)
        {
            printf("ERROR: Nu sunteți owner.\n");
        }
        else
        {
            printf("ERROR: Fără acces library.\n");
        }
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

void add_movie_to_collection()
{
    if (jwt_token[0] == '\0')
    {
        printf("FAIL: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int collection_id, movie_id;
    printf("collection_id=");
    scanf("%d", &collection_id);
    printf("movie_id=");
    scanf("%d", &movie_id);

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
    else if (status_code == 403)
    {
        if (strstr(response, "owner") != NULL)
        {
            printf("FAIL: Nu sunteți owner.\n");
        }
        else
        {
            printf("FAIL: Fără acces library.\n");
        }
    }
    else if (status_code == 400)
    {
        printf("FAIL: Date invalide/incomplete.\n");
    }
    else
    {
        printf("FAIL: Cod de status neașteptat: %d\n", status_code);
    }

    free(response);
    close_connection(sockfd);
}

void delete_movie_from_collection()
{
    if (jwt_token[0] == '\0')
    {
        printf("ERROR: Nu aveți acces la library! (JWT token lipsă)\n");
        return;
    }

    int collection_id, movie_id;
    printf("collection_id=");
    scanf("%d", &collection_id);
    printf("movie_id=");
    scanf("%d", &movie_id);

    int sockfd = open_connection(host, port, AF_INET, SOCK_STREAM, 0);

    char url[256];
    snprintf(url, sizeof(url), "/api/v1/tema/library/collections/%d/movies/%d", collection_id, movie_id);

    char *headers[1];
    char auth_header[256];
    snprintf(auth_header, sizeof(auth_header), "Authorization: Bearer %s", jwt_token);
    headers[0] = auth_header;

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
        printf("SUCCESS: Film șters din colecție\n");
    }
    else if (status_code == 403)
    {
        if (strstr(response, "owner") != NULL)
        {
            printf("ERROR: Nu sunteți owner.\n");
        }
        else
        {
            printf("ERROR: Fără acces library.\n");
        }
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
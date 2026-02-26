#include <stdlib.h> /* exit, atoi, malloc, free */
#include <stdio.h>
#include <unistd.h>     /* read, write, close */
#include <string.h>     /* memcpy, memset */
#include <sys/socket.h> /* socket, connect */
#include <netinet/in.h> /* struct sockaddr_in, struct sockaddr */
#include <netdb.h>      /* struct hostent, gethostbyname */
#include <arpa/inet.h>
#include "helper.h"
#include "request.h"

char *compute_get_request_with_headers(
    char *host,
    char *url,
    char *query_params,
    char **headers, int headers_count,
    char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    if (query_params != NULL)
    {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    }
    else
    {
        sprintf(line, "GET %s HTTP/1.1", url);
    }
    compute_message(message, line);

    // Step 2: add the host
    memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Step 3: add custom headers (if any)
    for (int i = 0; i < headers_count; i++)
    {
        compute_message(message, headers[i]);
    }

    // Step 4: add cookies (if any)
    if (cookies != NULL && cookies_count > 0)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    // Step 5: add final new line
    compute_message(message, "");

    free(line);
    return message;
}

char *compute_get_request(char *host, char *url, char *query_params,
                          char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    if (query_params != NULL)
    {
        sprintf(line, "GET %s?%s HTTP/1.1", url, query_params);
    }
    else
    {
        sprintf(line, "GET %s HTTP/1.1", url);
    }

    compute_message(message, line);

    // Step 2: add the host

    memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Step 3 (optional): add headers and/or cookies, according to the protocol format
    if (cookies != NULL)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }
    // Step 4: add final new line
    compute_message(message, "");
    free(line);
    return message;
}

char *compute_post_request_with_headers(
    char *host,
    char *url,
    char *content_type,
    char **body_data, int body_data_fields_count,
    char **headers, int headers_count,
    char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(BUFLEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);

    // Step 2: add Host header
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Step 3: add custom headers (if any)
    for (int i = 0; i < headers_count; i++)
    {
        compute_message(message, headers[i]);
    }

    // Step 4: add Content-Type and Content-Length
    if (body_data != NULL && body_data_fields_count > 0)
    {
        strcat(body_data_buffer, body_data[0]);
        sprintf(line, "Content-Type: %s", content_type);
        compute_message(message, line);
        sprintf(line, "Content-Length: %ld", strlen(body_data_buffer));
        compute_message(message, line);
    }

    // Step 5: add cookies (optional)
    if (cookies != NULL && cookies_count > 0)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    // Step 6: add final new line
    compute_message(message, "");

    // Step 7: add body data
    for (int i = 0; i < body_data_fields_count; i++)
    {
        strcat(message, body_data[i]);
        if (i < body_data_fields_count - 1)
        {
            strcat(message, "&");
        }
    }

    free(line);
    free(body_data_buffer);
    return message;
}

char *compute_post_request(char *host, char *url, char *content_type, char **body_data,
                           int body_data_fields_count, char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));
    char *body_data_buffer = calloc(BUFLEN, sizeof(char));

    // Step 1: write the method name, URL and protocol type
    sprintf(line, "POST %s HTTP/1.1", url);
    compute_message(message, line);

    // Step 2: add Host header
    // memset(line, 0, LINELEN);
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Step 3: add Content-Type and Content-Length
    if (body_data != NULL && body_data_fields_count > 0)
    {
        // For JSON, we assume the entire payload is in body_data[0]
        strcat(body_data_buffer, body_data[0]);

        // memset(line, 0, LINELEN);
        sprintf(line, "Content-Type: %s", content_type);
        compute_message(message, line);

        // memset(line, 0, LINELEN);
        sprintf(line, "Content-Length: %ld", strlen(body_data_buffer));
        compute_message(message, line);
    }

    // Step 4: add cookies (optional)
    if (cookies != NULL && cookies_count > 0)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    compute_message(message, "");
    for(int i = 0; i < body_data_fields_count; i++)
    {
        strcat(message, body_data[i]);
        if (i < body_data_fields_count - 1)
        {
            strcat(message, "&");
        }
    }


    free(line);
    free(body_data_buffer);
    return message;
}

char *compute_delete_request_with_headers(
    char *host,
    char *url,
    char *query_params,
    char **headers, int headers_count,
    char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Step 1: write the method name, URL, request params (if any) and protocol type
    if (query_params != NULL)
    {
        sprintf(line, "DELETE %s?%s HTTP/1.1", url, query_params);
    }
    else
    {
        sprintf(line, "DELETE %s HTTP/1.1", url);
    }
    compute_message(message, line);

    // Step 2: add the host
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Step 3: add custom headers (if any)
    for (int i = 0; i < headers_count; i++)
    {
        compute_message(message, headers[i]);
    }

    // Step 4: add cookies (if any)
    if (cookies != NULL && cookies_count > 0)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    // Step 5: add final new line
    compute_message(message, "");

    free(line);
    return message;
}
char *compute_delete_request(char *host, char *url, char *query_params,
                             char **cookies, int cookies_count)
{
    char *message = calloc(BUFLEN, sizeof(char));
    char *line = calloc(LINELEN, sizeof(char));

    // Linie de început
    if (query_params != NULL)
    {
        sprintf(line, "DELETE %s?%s HTTP/1.1", url, query_params);
    }
    else
    {
        sprintf(line, "DELETE %s HTTP/1.1", url);
    }
    compute_message(message, line);

    // Host
    sprintf(line, "Host: %s", host);
    compute_message(message, line);

    // Cookies (dacă există)
    if (cookies != NULL && cookies_count > 0)
    {
        memset(line, 0, LINELEN);
        strcat(line, "Cookie: ");
        for (int i = 0; i < cookies_count; i++)
        {
            strcat(line, cookies[i]);
            if (i < cookies_count - 1)
            {
                strcat(line, "; ");
            }
        }
        compute_message(message, line);
    }

    // Linie goală între header și body
    compute_message(message, "");

    free(line);
    return message;
}

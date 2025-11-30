#pragma once

/**
 * @file caramba/http.h
 * @brief Tiny HTTP client.
 */

#include <stdbool.h>
#include <sys/uio.h>
#include <caramba/iovecs.h>
#include <caramba/slice.h>

#ifdef __cplusplus
extern "C" {
#endif

enum http_method
{
    HTTP_METHOD_GET,
    HTTP_METHOD_HEAD,
    HTTP_METHOD_POST,
    HTTP_METHOD_PUT,
    HTTP_METHOD_DELETE,
    HTTP_METHOD_TRACE,
    HTTP_METHOD_CONNECT,
    HTTP_METHOD_OPTIONS,
    HTTP_METHOD_UNKNOWN,
};

/**
 * @brief HTTP message
 * 
 * A HTTP message structure contains the common parts to a HTTP request and a HTTP response.
 */
struct http_message
{
    /** @brief requested method (GET, POST, PUT...) */
    enum http_method method: 8;
    /** @brief Is request this a request header */
    bool is_request;
    /** @brief should the connection be closed after receiving the body? */
    bool connection_close;
    /** @brief was the response body bounded? */
    bool is_content_bounded;
    /** @brief the length of the response body */
    unsigned content_length;
    /** @brief AWS request id included in the response header (if any) */
    slice_t aws_request_id;
    /** @brief pointer to the start of the response body */
    const void *body;
    /** @brief pointer to a string literal with a description of the error */
    const char *error;
    /** @brief string slice containing more information about the error */
    slice_t error_slice;
};
typedef struct http_message http_message_t;

/**
 * @brief HTTP request
 * 
 * The parsed request to a HTTP service
 */
struct http_request
{
    /** @brief common request/response message fields */
    http_message_t m;
    /** @brief requested path */
    slice_t path;
};
typedef struct http_request http_request_t;

/**
 * @brief HTTP response
 * 
 * The parsed response from the HTTP service.
 */
struct http_response
{
    /** @brief common request/response message fields */
    http_message_t m;
    /** @brief string slice containing the status reason */
    slice_t status_reason;
    /** @brief the status code */
    unsigned status_code;
};
typedef struct http_response http_response_t;


#define HTTP_NO_ERROR ((const char *)0)

/**
 * @brief Send a HTTP request and receive the response.
 * 
 * @param fd connected socket to the HTTP server
 * @param request a HTTP request to send
 * @param response where to store the HTTP response received
 * 
 * @returns 0 on success, -1 on error.
 */
int http_make_request(int fd, iovecs_t *request, http_response_t *response);

#ifdef __cplusplus
}
#endif

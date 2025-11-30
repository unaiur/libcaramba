#include <stdio.h>

#include <caramba/log.h>
#include <caramba/mem.h>

#include "http_msg.h"
#include "http_header.h"

const char *HTTP_ERROR_UNSUPPORTED_VERSION = "HTTP version is not supported";
const char *HTTP_ERROR_INVALID_STATUS_CODE = "HTTP status code is invalid";
const char *HTTP_ERROR_TOO_LONG_MESSAGE = "HTTP message is too large";
const char *HTTP_ERROR_CONNECTION_CLOSE = "TCP connection closed unexpectedly";
const char *HTTP_ERROR_UNSUPPORTED_METHOD = "HTTP method is not supported";
const char *HTTP_ERROR_TOO_LARGE_PATH = "HTTP path is too large";

static void handle_status_code(http_parser_t *parser, http_message_t *message);
static void handle_status_reason(http_parser_t *parser, http_message_t *message);
static void handle_header(http_parser_t *parser, http_message_t *message);
static void handle_sized_body(http_parser_t *parser, http_message_t *message);

static void handle_unbounded_body(http_parser_t *parser, http_message_t *message)
{
    (void)message;
    (void)parser;
}
static void handle_error(http_parser_t *parser, http_message_t *message)
{
    (void)message;
    (void)parser;
}
static void handle_finish(http_parser_t *parser, http_message_t *message)
{
    (void)message;
    (void)parser;
}

static inline const char *advance(const char *ptr, const char *end, int c)
{
    ptr = memchr(ptr, c, end - ptr);
    return ptr ? ptr : end;
}

static const slice_t VALID_HTTP_METHODS[] = {
    SLICE_LITERAL("GET"),
    SLICE_LITERAL("HEAD"),
    SLICE_LITERAL("POST"),
    SLICE_LITERAL("PUT"),
    SLICE_LITERAL("DELETE"),
    SLICE_LITERAL("CONNECT"),
    SLICE_LITERAL("OPTIONS"),
    SLICE_LITERAL("TRACE"),
};

enum http_method http_parse_method(slice_t s)
{
    switch (slice_length(s)) {
        case 3:
            switch (*s.begin) {
                case 'G':
                    if (s.begin[1] == 'E' && s.begin[2] == 'T') {
                        return HTTP_METHOD_GET;
                    }
                    break;
                case 'P':
                    if (s.begin[1] == 'U' && s.begin[2] == 'T') {
                        return HTTP_METHOD_PUT;
                    }
            }
            break;
        case 4:
            switch (*s.begin) {
                case 'H':
                    if (s.begin[1] == 'E' && s.begin[2] == 'A' && s.begin[3] == 'D') {
                        return HTTP_METHOD_HEAD;
                    }
                    break;
                case 'P':
                    if (s.begin[1] == 'O' && s.begin[2] == 'S' && s.begin[3] == 'T') {
                        return HTTP_METHOD_POST;
                    }
            }
            break;
        case 5:
            if (slice_equal(s, SLICE_LITERAL('TRACE'))) {
                return HTTP_METHOD_TRACE;
            }
            break;
        case 6:
            if (!slice_equal(s, SLICE_LITERAL('DELETE'))) {
                return HTTP_METHOD_DELETE;
            }
            break;
        case 7:
            if (slice_equal(s, SLICE_LITERAL('CONNECT'))) {
                return HTTP_METHOD_CONNECT;
            }
            if (slice_equal(s, SLICE_LITERAL('OPTIONS'))) {
                return HTTP_METHOD_OPTIONS;
            }
    }
    return HTTP_METHOD_UNKNOWN;
}

bool http_message_has_body(http_message_t *msg)
{
    if (msg->is_request) {
        return msg->is_content_bounded;
    } else {
        if (msg->method == HTTP_METHOD_HEAD) {
            return false;
        }
        http_response_t *resp = (http_response_t*)msg;
        if (resp->status_code == 204) {
            return false;
        }
        if (resp->status_code == 200) {
            return msg->method != HTTP_METHOD_CONNECT;
        }
        return true;
    }
}

static slice_t HTTP_VERSION_1_1 = SLICE_LITERAL("HTTP/1.1");
static void handle_http_version(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, min(start + 9, parser->buffer.ptr), ' ');
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_http_version;
    } else if (!slice_equals((slice_t){start, ptr}, HTTP_VERSION_1_1)) {
        message->error = HTTP_ERROR_UNSUPPORTED_VERSION;
        message->error_slice = (slice_t){start, ptr};
        parser->handler = handle_error;
	} else {
        parser->field_start = ++ptr;
        handle_status_code(parser, message);
    }
}


static void handle_status_code(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, min(start + 4, parser->buffer.ptr), ' ');
    http_response_t *response = (http_response_t *)message;
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_status_code;
    } else if (ptr - start != 3 || slice_parse_unsigned((slice_t){start, ptr}, &response->status_code)) {
        message->error = HTTP_ERROR_INVALID_STATUS_CODE;
        message->error_slice = (slice_t){start, ptr};
        parser->handler = handle_error;
	} else {
        parser->field_start = ++ptr;
        handle_status_reason(parser, message);
    }
}

static void handle_status_reason(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, parser->buffer.ptr, '\n');
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_status_reason;
    } else {
        http_response_t *response = (http_response_t *)message;
        response->status_reason = slice_trim((slice_t){start, ptr});
        parser->field_start = ++ptr;
        handle_header(parser, message);
    }
}

static void handle_header(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = start;
    for (;;) {
        ptr = advance(ptr, parser->buffer.ptr, '\n');
        if (ptr == parser->buffer.ptr) {
            parser->field_start = start;
            parser->handler = handle_header;
            return;
        }
        if (ptr - start == 0 || (ptr - start == 1 && *start == '\r')) {
            // Check for end of headers.
            message->body = parser->field_start = ++ptr;
            LOG_DEBUG("HTTP headers are complete with %zu bytes", ptr - parser->buffer.begin);
            if (!http_message_has_body(message)) {
                message->is_content_bounded = true;
                message->content_length = 0;
                parser->handler = handle_finish;
            } else if (message->is_content_bounded) {
                handle_sized_body(parser, message);
            } else {
                message->connection_close = true;
                parser->handler = handle_unbounded_body;
            }
            return;
        }
        // Peek next byte to check if it is a continuation line.
        if (++ptr == parser->buffer.ptr) {
            parser->field_start = start;
            parser->handler = handle_header;
            return;
        }

        if (*ptr != ' ' && *ptr != '\t') {
            // It is not a continuation line, so the header is complete.
            if (http_parse_header(message, slice_rtrim((slice_t){start, ptr - 1})) < 0) {
                parser->handler = handle_error;
                return;
            }
            start = ptr;
        }
    }
}

static void handle_sized_body(http_parser_t *parser, http_message_t *message)
{
    size_t received_length = parser->buffer.ptr - parser->field_start;
    if (message->content_length <= received_length) {
        if (message->content_length < received_length) {
            message->connection_close = true;
        }
        parser->handler = handle_finish;
    } else {
        parser->handler = handle_sized_body;
    }
}

static http_parser_t http_init_parser(state_handler_t init_handler)
{
    buffer_t buffer = mem_lock();
    return (http_parser_t) {
        .buffer = buffer,
        .field_start = buffer.begin,
        .handler = init_handler,
    };
}

http_parser_t http_init_response_parser()
{
    return http_init_parser(handle_http_version);
}

/*
 * Request parsing code
 */
static void handle_request_version(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, min(start + 9, parser->buffer.ptr), ' ');
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_request_version;
    } else if (!slice_equals((slice_t){start, ptr}, HTTP_VERSION_1_1)) {
        message->error = HTTP_ERROR_UNSUPPORTED_VERSION;
        message->error_slice = (slice_t){start, ptr};
        parser->handler = handle_error;
	} else {
        parser->field_start = ++ptr;
        message->is_request = true;
        handle_header(parser, message);
    }
}

static void handle_request_path(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, min(start + MAX_HTTP_REQUEST_PATH_LENGTH, parser->buffer.ptr), ' ');
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_request_path;
    } else if (*ptr != ' ') {
        message->error = HTTP_ERROR_TOO_LARGE_PATH;
        message->error_slice = (slice_t){start, ptr};
        parser->handler = handle_error;
    } else {
        http_request_t *request = (http_request_t *)message;
        request->path = (slice_t){ start, ptr };
        parser->field_start = ++ptr;
        handle_request_version(parser, message);
    }
}

static void handle_request_method(http_parser_t *parser, http_message_t *message)
{
    const char *start = parser->field_start;
    const char *ptr = advance(start, min(start + 9, parser->buffer.ptr), ' ');
    if (ptr == parser->buffer.ptr) {
        parser->handler = handle_request_method;
	} else if ((message->method = http_parse_method((slice_t){start, ptr})) == HTTP_METHOD_UNKNOWN) {
        message->error = HTTP_ERROR_UNSUPPORTED_METHOD;
        message->error_slice = (slice_t){start, ptr};
        parser->handler = handle_error;
    } else {
        parser->field_start = ++ptr;
        handle_request_path(parser, message);
    }
}

http_parser_t http_init_request_parser()
{
    return http_init_parser(handle_request_method);
}

int http_parse_message(http_parser_t *parser, http_message_t *message, bool no_more_data)
{
    LOG_DEBUG(no_more_data ? "Received connection close" : "Received more data of HTTP message");
    if (no_more_data) {
        if (parser->handler == handle_unbounded_body) {
            message->content_length = parser->buffer.ptr - (const char *)(message->body);
            mem_unlock_and_commit(&parser->buffer);
            return 0;
        }
        message->error = HTTP_ERROR_CONNECTION_CLOSE;
        LOG_ERROR("HTTP request failed: %s", message->error);
        mem_unlock_and_rollback(&parser->buffer);
        return -1;
    }

    (*parser->handler)(parser, message);
    if (parser->handler == handle_error) {
        LOG_ERROR("HTTP request failed: %s (%.*s)", 
            message->error, slice_length(message->error_slice), message->error_slice.begin);
        message->connection_close = true;
        mem_unlock_and_commit(&parser->buffer);
        return -1;
    }
    if (parser->handler == handle_finish) {
        mem_unlock_and_commit(&parser->buffer);
        return 0;
    }
    if (buffer_size(&parser->buffer) >= MAX_HTTP_MESSAGE_LENGTH) {
        message->error = HTTP_ERROR_TOO_LONG_MESSAGE;
        LOG_ERROR("HTTP request failed: %s", message->error);
        mem_unlock_and_rollback(&parser->buffer);
        return -1;
    }
    return 1;
}

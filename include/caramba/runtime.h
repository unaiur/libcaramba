#pragma once
#include <stddef.h>

/**
 * @file caramba/runtime.h
 * @brief High level routines to handle AWS Lambda invocations
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief AWS Lambda invocation request
 *
 * This structure contains information about a AWS Lambda invocation
 * request.
 */
struct runtime_request {
  /** @brief AWS request id */
  const char *aws_request_id;
  /** @brief Pointer to the request or response body */
  const void *body;
  /** @brief Length of the request or response body in bytes */
  unsigned body_length;
};
typedef struct runtime_request runtime_request_t;

/**
 * @brief Initializes the runtime context
 *
 * It reads and parses AWS Lambda Runtime endpoint from environment.
 *
 * If the information is not found, the program aborts.
 */
void runtime_init();

/**
 * @brief Get next AWS lambda invocation request.
 *
 * It connects to the AWS Lambda Runtime endpoint (if required) and request
 * the next invocation request. If there is any error, it retries 2 times
 * and then aborts and finishes the program.
 *
 * @returns the next invocation request
 */
runtime_request_t runtime_get_next_request();

/**
 * @brief Send a successful invocation response.
 *
 * It connects to the AWS Lambda Runtime endpoint (if required) and sends
 * the response to an invocation request. If there is any error,
 * it retries 2 times and then aborts and finishes the program.
 *
 * The request result is in req->body and req->body_length.
 *
 * @param req information about the request result
 */
void runtime_send_response(runtime_request_t *req);

/**
 * @brief Send an unsuccessful invocation error.
 *
 * It connects to the AWS Lambda Runtime endpoint (if required) and reports
 * aninvocation request as failed. If there is any error,
 * it retries 2 times and then aborts and finishes the program.
 *
 * @param error_type is the kind of error. Lambda accepts any string, but we
 * recommend a format of <category.reason>. For example: Runtime.NoSuchHandler,
 * Runtime.APIKeyNotFound, Runtime.ConfigInvalid or Runtime.UnknownReason.
 * @param message is a text message explaining the error.
 */
void runtime_send_error(runtime_request_t *req, char *error_type,
                        char *message);

#ifdef __cplusplus
}
#endif

# Caramba: C Runtime for AWS Lambda

Runtime to implement AWS Lambda functions as tiny and simple C programs.

A C runtime is much faster than Python or Node.Js runtimes and consumes less resources. Therefore, it helps consume less energy and reduces the global warming.

I will ignore completely Java, that have insane cold start durations that should be measured in seconds instead of milliseconds.

# How To build and upload example lambda
I recommend using an Alpine Linux docker container to compile this project.

You can build the container using:
```bash
docker build -t libcaramba .
```

You can upload the sample lambda to AWS with these commands:
```bash
mkdir -p dist
docker run -v "$PWD/dist:dist" libcaramba cp build/minsize/lambda-echo-bravo.zip dist
```

Then, you can upload it using following commands:
```
# Recommended: Update your credentials in the host using SSO
# Alternative: you can use any other AWS-CLI auth mechanism that you wish
aws sso login

scripts/upload-lambda-zip lambda-echo-bravo dist/lambda-echo-bravo.zip
```

# Develop

```
watchman-make -p 'src/**' 'include/**' 'examples/**' '**/meson.build' --run docker run -v "$PWD/dist:dist" libcaramba meson compile -C build/minsize
```

# How To Use

You can use libcaramba from your Meson project just importing it as a subdir or a subproject.

You can see our examples about how to use it and the documentation included in the header files.

# Benchmarks

Comparison table of our `echo-bravo` example (a simple echo function)
compiled using Alpine Linux 3.17 and statically linked with simple
echo lambdas implemented in Python 3.9 and Node.JS 18.

All experiments were running using ARM architecture and 128MB of RAM.

## Duration (milliseconds)
| Runtime | Start | Average | St. Deviation |
| ------- | ----- | ------- | ------------------ |
| C       | Cold |   2.30 | 0.32 |
| Python  | Cold |  99.71 | 3.58 |
| Node.JS | Cold | 228.61 | 7.62 |
| C       | Warm |   0.95 | 0.21 |
| Python  | Warm |   1.22 | 0.16 |
| Node.JS | Warm |  13.03 | 5.52 |


## Memory (MiB)

| C | Python | Node.JS |
| - | ------ | ------- |
| 9 | 35     | 63 |

## Experiment Data
### C

| N | Duration | Init | Total |
| - | -------- | ---- | ----- |
| 0 | 1.14 | 1.94 | 3.08 |
| 1 | 1.19 | 1.34 | 2.53 |
| 2 | 0.81 | 1.26 | 2.07 |
| 3 | 0.72 | 1.41 | 2.13 |
| 4 | 0.74 | 1.56 | 2.29 |
| 5 | 0.84 | 1.25 | 2.09 |
| 6 | 1.17 | 1.13 | 2.30 |
| 7 | 1.12 | 1.19 | 2.31 |
| 8 | 1.12 | 1.13 | 2.25 |
| 9 | 0.72 | 1.19 | 1.91 |

### Python experiments

Program:

``` python
def lambda_handler(event, context):
    return event
```

| N | Duration | Init | Total |
| - | -------- | ---- | ----- |
| 0 | 1,29 | 100,82 | 102,11 |
| 1 | 1,10 | 100,32 | 101,42 |
| 2 | 1,23 |  96,98 |  98,21 |
| 3 | 1,25 |  99,07 | 100,32 |
| 4 | 1,11 |  97,56	|  98,67 |
| 5 | 0,95 |  91,72 |  92,67 |
| 6 | 1,52 |  94,91 |  96,43 |
| 7 | 1,10 | 100,18	| 101,28 |
| 8 | 1,26 | 104,77	| 106,03 |
| 9 | 1,40 |  98,59 |  99,99 |

### Node.JS experiments

Program:
``` js
export const handler = async(event) => {
    return event;
};
```

| N | Duration | Init | Total |
| - | -------- | ---- | ----- |
| 0	|  7,03	| 212,76 | 219,79 |
| 1	| 14,87	| 215,91 | 230,78 |
| 2	|  8,42	| 214,43 | 222,85 |
| 3	| 16,93	| 214,04 | 230,97 |
| 4	|  2,72	| 214,31 | 217,03 |
| 5	| 14,19	| 216,99 | 231,18 |
| 6	| 20,07	| 217,18 | 237,25 |
| 7	| 15,16	| 223,90 | 239,06 |
| 8	| 11,88	| 210,54 | 222,42 |
| 9	| 19,00	| 215,78 | 234,78 |

# Security Considerations

This library is designed specifically for the AWS Lambda execution environment
and makes several assumptions based on that context:

- **Not Thread-Safe**: This library is designed for single-threaded Lambda
  functions. Global state in `mem.c` and `runtime.c` is not protected by locks.
  Do not use this library in multi-threaded applications.

- **Environment Variables**: The library trusts the `AWS_LAMBDA_RUNTIME_API`
  environment variable without sanitization. This is safe because Lambda
  environment variables are controlled by the AWS Lambda service and cannot be
  modified by untrusted parties.

- **No TLS Support**: The HTTP client communicates without TLS encryption. This
  is acceptable because it only communicates with the Lambda Runtime API daemon
  running on localhost within the Lambda execution environment.

#include <stdio.h>
#include <stdlib.h>
#include <caramba/runtime.h>

int main()
{
    runtime_init();
    for (;;) {
        runtime_request_t req = runtime_get_next_request();
        runtime_send_response(&req);
    }
}

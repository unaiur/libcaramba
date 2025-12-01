#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <string.h>
#include <unistd.h>

#include "slice_matchers.h"
#include <caramba/runtime.h>

TEST(RuntimeInitDeathTest, should_fail_if_runtime_api_env_var_is_not_defined) {
  unsetenv("AWS_LAMBDA_RUNTIME_API");
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "Unable to retrieve AWS_LAMBDA_RUNTIME_API environment variable");
}

TEST(RuntimeInitDeathTest,
     should_fail_if_runtime_api_env_var_does_not_have_a_port) {
  setenv("AWS_LAMBDA_RUNTIME_API", "127.0.0.1", 1);
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "No TCP port specified in AWS_LAMBDA_RUNTIME_API");
}

TEST(RuntimeInitDeathTest,
     should_fail_if_runtime_api_env_var_does_not_have_a_valid_ip_address) {
  setenv("AWS_LAMBDA_RUNTIME_API", "localhost:8080", 1);
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "Error [-0-9]* parsing runtime api host localhost: ");
}

TEST(RuntimeInitDeathTest,
     should_fail_if_runtime_api_env_var_does_not_have_a_valid_port) {
  setenv("AWS_LAMBDA_RUNTIME_API", "127.0.0.1:8080Z", 1);
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "Error parsing runtime api port 8080Z: invalid port");
}

TEST(RuntimeInitDeathTest, should_fail_if_runtime_api_env_var_have_a_0_port) {
  setenv("AWS_LAMBDA_RUNTIME_API", "127.0.0.1:0", 1);
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "Error parsing runtime api port 0: invalid port");
}

TEST(RuntimeInitDeathTest,
     should_fail_if_runtime_api_env_var_have_a_too_large_port) {
  setenv("AWS_LAMBDA_RUNTIME_API", "127.0.0.1:65536", 1);
  ASSERT_EXIT(runtime_init(), testing::KilledBySignal(SIGABRT),
              "Error parsing runtime api port 65536: invalid port");
}

TEST(RuntimeInitDeathTest, should_fail_if_unable_to_connect_to_runtime_api) {
  setenv("AWS_LAMBDA_RUNTIME_API", "127.0.0.1:1", 1);
  runtime_init();
  ASSERT_EXIT(runtime_get_next_request(), testing::KilledBySignal(SIGABRT),
              "Error [0-9]* connecting to runtime API: Connection refused");
}

/* Simulate a HTTP server to perform the remaining tests */
#if 0
class BufferTest : public testing::Test {
protected:
    void SetUp() override {
        pipe_fds[0] = pipe_fds[1] = -1;
        thread_created = false;
    }

    void TearDown() override {
        for (int i = 0; i < 2; ++i) {
            if (pipe_fds[i] != -1) {
                close(pipe_fds[i]);
                pipe_fds[i] = -1;
            }
        }
        if (thread_created) {
            EXPECT_EQ(0, pthread_kill(thread, SIGTERM));
            EXPECT_EQ(0, pthread_join(thread, 0));
            EXPECT_EQ(0, pthread_barrier_destroy(&barrier));
            thread_created = false;
        }
    }

public:
    int GetReadPipeFd() {
        if (pipe_fds[0] == -1) {
            if (pipe(pipe_fds) < 0) {
                ADD_FAILURE() << "Error creating pipe: " << strerror(errno);
                return -1;
            }
        }
        return pipe_fds[0];
    }

    void WriteToPipe(slice_t s) {
        size_t len = slice_length(s);
        ssize_t written = write(pipe_fds[1], s.begin, len);
        if (written < 0) {
            FAIL() << "Error writting to the pipe: " << strerror(errno);
        } else if (static_cast<unsigned>(written) != len) {
            FAIL() << "Unable to write all " << len << " bytes through the pipe";
        }
    }

    void CloseWritePipe() {
        ASSERT_EQ(0, close(pipe_fds[1])) << "Error closing the pipe: " << strerror(errno);
        pipe_fds[1] = -1;
    }

    void CreateThread(void *(*routine)(BufferTest *arg)) {
        ASSERT_FALSE(thread_created);
        int err = pthread_create(&thread, 0, reinterpret_cast<void *(*)(void *)>(routine), this);
        ASSERT_EQ(0, err) << "Error creating a new thread: " << strerror(err);
        thread_created = true;
        ASSERT_EQ(0, pthread_barrier_init(&barrier, 0, 2));
    }

    void BarrierWait() {
        pthread_barrier_wait(&barrier);
    }

    pthread_t thread;
    pthread_barrier_t barrier;
    bool thread_created;
    int pipe_fds[2];
};

TEST_F(BufferTest, null_buffer_should_report_correct_sizes) {
    EXPECT_TRUE(buffer_is_full(&buffer0));
    EXPECT_TRUE(buffer_is_empty(&buffer0));
    EXPECT_EQ(0, buffer_size(&buffer0));
    EXPECT_EQ(0, buffer_avail(&buffer0));
    EXPECT_EQ(0, buffer_capacity(&buffer0));
}

TEST_F(BufferTest, small_buffer_should_report_correct_sizes) {
    EXPECT_FALSE(buffer_is_full(&buffer8));
    EXPECT_TRUE(buffer_is_empty(&buffer8));
    EXPECT_EQ(0, buffer_size(&buffer8));
    EXPECT_EQ(8, buffer_avail(&buffer8));
    EXPECT_EQ(8, buffer_capacity(&buffer8));
}

TEST_F(BufferTest, append_write_char_should_fail_on_full_buffer) {
    EXPECT_EQ(-1, buffer_append_char(&buffer0, 'a'));
    EXPECT_EQ(0, buffer_size(&buffer0));
    EXPECT_EQ(0, buffer_avail(&buffer0));
    EXPECT_EQ(0, buffer_capacity(&buffer0));
}

TEST_F(BufferTest, append_char_should_work_on_non_full_buffer) {
    buffer_reset(&buffer8);
    EXPECT_EQ(1, buffer_append_char(&buffer8, 'a'));
    EXPECT_EQ(1, buffer_size(&buffer8));
    EXPECT_EQ(7, buffer_avail(&buffer8));
    EXPECT_EQ(8, buffer_capacity(&buffer8));
}


TEST_F(BufferTest, append_slice_should_do_nothing_on_null_buffer) {
    EXPECT_EQ(-1, buffer_append_slice(&buffer0, SLICE_LITERAL("a")));
    EXPECT_EQ(0, buffer_size(&buffer0));
    EXPECT_EQ(0, buffer_avail(&buffer0));
    EXPECT_EQ(0, buffer_capacity(&buffer0));
}

TEST_F(BufferTest, append_slice_should_clip_input_when_too_large) {
    buffer_reset(&buffer8);
    EXPECT_EQ(-1, buffer_append_slice(&buffer8, slice10));
    EXPECT_EQ(8, buffer_size(&buffer8));
    EXPECT_EQ(0, buffer_avail(&buffer8));
    EXPECT_EQ(8, buffer_capacity(&buffer8));
    EXPECT_TRUE(slice_equals(buffer_to_slice(&buffer8), slice8));
}

TEST_F(BufferTest, append_slice_should_copy_full_input_when_fits) {
    buffer_reset(&buffer1k);
    EXPECT_EQ(10, buffer_append_slice(&buffer1k, slice10));
    EXPECT_EQ(10, buffer_size(&buffer1k));
    EXPECT_EQ(1014, buffer_avail(&buffer1k));
    EXPECT_EQ(1024, buffer_capacity(&buffer1k));
    EXPECT_TRUE(slice_equals(buffer_to_slice(&buffer1k), slice10));
}

TEST_F(BufferTest, read_once_from_fd_should_fail_on_invalid_fd) {
    buffer_reset(&buffer1k);
    testing::internal::CaptureStderr();
    ASSERT_EQ(-1, buffer_read_once_from_fd(&buffer1k, -1));
    ASSERT_THAT(testing::internal::GetCapturedStderr(), testing::ContainsRegex("Error [-0-9]* reading from file descriptor: "));
}

TEST_F(BufferTest, read_once_from_fd_should_fail_on_full_buffer) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice8);
    CloseWritePipe();
    testing::internal::CaptureStderr();
    ASSERT_EQ(-1, buffer_read_once_from_fd(&buffer0, fd));
    ASSERT_THAT(testing::internal::GetCapturedStderr(), testing::HasSubstr("Error reading from file descriptor: out of memory"));
}

TEST_F(BufferTest, read_once_from_fd_should_return_0_on_eof) {
    int fd = GetReadPipeFd();
    CloseWritePipe();
    buffer_reset(&buffer1k);
    ASSERT_EQ(0, buffer_read_once_from_fd(&buffer1k, fd));
    ASSERT_TRUE(buffer_is_empty(&buffer1k));
}

TEST_F(BufferTest, read_once_from_fd_should_return_available_data) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice8);
    buffer_reset(&buffer1k);
    ASSERT_EQ(8, buffer_read_once_from_fd(&buffer1k, fd));
    ASSERT_TRUE(slice_equals(slice8, buffer_to_slice(&buffer1k)));
}

TEST_F(BufferTest, read_once_from_fd_should_not_read_past_end_of_buffer) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice10);
    buffer_reset(&buffer8);
    ASSERT_EQ(8, buffer_read_once_from_fd(&buffer8, fd));
    ASSERT_TRUE(slice_equals(slice8, buffer_to_slice(&buffer8)));

    CloseWritePipe();
    buffer_reset(&buffer1k);
    ASSERT_EQ(2, buffer_read_once_from_fd(&buffer1k, fd));
    ASSERT_TRUE(slice_equals(SLICE_LITERAL("89"), buffer_to_slice(&buffer1k)));
}

TEST_F(BufferTest, read_nbytes_from_fd_should_fail_on_invalid_fd) {
    buffer_reset(&buffer1k);
    testing::internal::CaptureStderr();
    ASSERT_EQ(-1, buffer_read_nbytes_from_fd(&buffer1k, -1, 8));
    ASSERT_THAT(testing::internal::GetCapturedStderr(), testing::ContainsRegex("Error [-0-9]* reading from file descriptor: "));
}

TEST_F(BufferTest, read_nbytes_from_fd_should_fail_on_full_buffer) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice8);
    testing::internal::CaptureStderr();
    ASSERT_EQ(-1, buffer_read_nbytes_from_fd(&buffer0, fd, 8));
    ASSERT_THAT(testing::internal::GetCapturedStderr(), testing::HasSubstr("Error reading from file descriptor: out of memory"));
}

TEST_F(BufferTest, read_nbytes_from_fd_should_not_read_more_bytes_requested) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice10);
    buffer_reset(&buffer1k);
    ASSERT_EQ(8, buffer_read_nbytes_from_fd(&buffer1k, fd, 8));
    ASSERT_TRUE(slice_equals(slice8, buffer_to_slice(&buffer1k)));

    buffer_reset(&buffer1k);
    ASSERT_EQ(2, buffer_read_once_from_fd(&buffer1k, fd));
    ASSERT_TRUE(slice_equals(SLICE_LITERAL("89"), buffer_to_slice(&buffer1k)));
}

TEST_F(BufferTest, read_nbytes_from_fd_can_read_less_bytes_on_eof) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice8);
    CloseWritePipe();
    buffer_reset(&buffer1k);
    ASSERT_EQ(8, buffer_read_nbytes_from_fd(&buffer1k, fd, 20));
    ASSERT_TRUE(slice_equals(slice8, buffer_to_slice(&buffer1k)));
}

volatile unsigned done = 0;
static void *WriteAsyncNoClose(BufferTest *test) {
    test->BarrierWait();
    test->WriteToPipe(slice_sub(slice8, 0, 4));
    usleep(20000);
    done = 1;
    test->WriteToPipe(slice_sub(slice8, 4, UINT_MAX));
    return 0;
}

TEST_F(BufferTest, read_nbytes_from_fd_should_wait_for_the_given_bytes) {
    int fd = GetReadPipeFd();
    buffer_reset(&buffer1k);
    CreateThread(WriteAsyncNoClose);
    BarrierWait();
    ASSERT_EQ(8, buffer_read_nbytes_from_fd(&buffer1k, fd, 8));
    ASSERT_TRUE(done);
    ASSERT_TRUE(slice_equals(slice8, buffer_to_slice(&buffer1k)));
}

static void *WriteAsyncClose(BufferTest *test) {
    test->BarrierWait();
    test->WriteToPipe(slice_sub(slice8, 0, 4));
    usleep(20000);
    done = 1;
    test->CloseWritePipe();
    return 0;
}

TEST_F(BufferTest, read_nbytes_from_fd_should_wait_until_close) {
    int fd = GetReadPipeFd();
    buffer_reset(&buffer1k);
    CreateThread(WriteAsyncClose);
    BarrierWait();
    ASSERT_EQ(4, buffer_read_nbytes_from_fd(&buffer1k, fd, 8));
    ASSERT_TRUE(done);
    ASSERT_TRUE(slice_equals(slice_sub(slice8, 0, 4), buffer_to_slice(&buffer1k)));
}

TEST_F(BufferTest, read_from_fd_until_end_should_wait_until_close) {
    int fd = GetReadPipeFd();
    buffer_reset(&buffer1k);
    CreateThread(WriteAsyncClose);
    BarrierWait();
    ASSERT_EQ(4, buffer_read_from_fd_until_end(&buffer1k, fd));
    ASSERT_TRUE(done);
    ASSERT_TRUE(slice_equals(slice_sub(slice8, 0, 4), buffer_to_slice(&buffer1k)));
}

TEST_F(BufferTest, read_from_fd_until_end_should_fail_if_buffer_is_filled) {
    int fd = GetReadPipeFd();
    WriteToPipe(slice10);

    buffer_reset(&buffer8);
    ASSERT_EQ(-1, buffer_read_from_fd_until_end(&buffer8, fd));
    ASSERT_THAT(buffer_to_slice(&buffer8), IsEqualSlice(slice8));
}

TEST_F(BufferTest, to_iovec_works_correctly)
{
    buffer_reset(&buffer1k);
    buffer_append_slice(&buffer1k, slice8);
    struct iovec iov = buffer_to_iovec(&buffer1k);
    ASSERT_EQ(storage1k, iov.iov_base);
    ASSERT_EQ(8, iov.iov_len);
}
#endif
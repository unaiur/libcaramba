#include <limits>

#include <gtest/gtest.h>
#include <caramba/mem.h>

TEST(MemTest, alloc_should_not_return_overlapping_memory) {
    mem_reset();
    size_t avail = mem_avail();
    for (int i = 1; i <= 8; ++i) {
        char *a = static_cast<char *>(mem_alloc(i));
        char *b = static_cast<char *>(mem_alloc(i));
        EXPECT_EQ(8, b - a) << "invalid amount of memory reserved";
        EXPECT_EQ(avail - 16, mem_avail()) << "invalid amount of memory left";
        mem_reset();
    }
    for (int i = 9; i <= 16; ++i) {
        char *a = static_cast<char *>(mem_alloc(i));
        char *b = static_cast<char *>(mem_alloc(i));
        EXPECT_EQ(16, b - a) << "invalid amount of memory reserved";
        EXPECT_EQ(avail - 32, mem_avail()) << "invalid amount of memory left";
        mem_reset();
    }
}


TEST(MemTest, lock_and_commit) {
    mem_reset();

    size_t avail = mem_avail();
    ASSERT_GT(avail, 8) << "invalid initial state";

    buffer_t buffer = mem_lock();
    ASSERT_EQ(0, mem_avail()) << "there is available memory after locking";

    buffer_append_char(&buffer, 'a');
    mem_unlock_and_commit(&buffer);

    EXPECT_EQ(1, buffer_size(&buffer)) << "invalid used bytes in the buffer";
    EXPECT_EQ(7, buffer_avail(&buffer)) << "invalid unused bytes in the buffer";
    EXPECT_EQ(avail - 8, mem_avail()) << "invalid amount of memory left in the pool";
}


TEST(MemTest, lock_and_rollback) {
    mem_reset();

    size_t avail = mem_avail();
    ASSERT_GT(avail, 8) << "invalid initial state";

    buffer_t buffer = mem_lock();
    ASSERT_EQ(0, mem_avail()) << "there is available memory after locking";

    buffer_append_char(&buffer, 'a');
    mem_unlock_and_rollback(&buffer);

    EXPECT_EQ(0, buffer_size(&buffer)) << "invalid used bytes in the buffer";
    EXPECT_EQ(0, buffer_avail(&buffer)) << "invalid unused bytes in the buffer";
    EXPECT_EQ(avail, mem_avail()) << "invalid amount of memory left in the pool";
}

TEST(MemDeadTests, must_dead_when_trying_to_allocate_from_a_locked_pool) {
    mem_reset();
    mem_lock();
    ASSERT_EXIT(mem_alloc(1), testing::KilledBySignal(SIGABRT), "out of memory");
}

TEST(MemDeadTests, must_dead_when_trying_to_allocate_a_huge_block_of_memory) {
    ASSERT_EXIT(mem_alloc(std::numeric_limits<size_t>::max()), testing::KilledBySignal(SIGABRT), "out of memory");
}

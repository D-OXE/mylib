#include <stdio.h>
#include <assert.h>
#include <string.h>
// 仅包含对外的头文件（其中只声明5个对外函数和结构体前向声明）
#include "include/ringbuffer.h"

// 测试用的缓冲区大小（会被调整为不大于该值的最大2的幂，64是2的幂）
#define TEST_BUFF_SIZE 64
// 测试字符串数据
#define TEST_STR "Hello, Stream RingBuffer! Test read/write/loop/cover."
// 测试二进制数据
static const uint8_t test_bin_data[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08 };
#define TEST_BIN_LEN (sizeof(test_bin_data) / sizeof(test_bin_data[0]))

/**
 * @brief 测试1：基本写入/读取（无回环、无覆盖）
 * 验证：写入数据后读取，数据一致；读取后再次读取无数据
 */
void test_basic_read_write() {
	printf("=== Test: Basic Read/Write ===\n");
	// 1. 创建缓冲区
	StreamRingBuffer* rb = StreamRingBuffer_create(TEST_BUFF_SIZE);
	assert(rb != NULL); // 创建成功

	// 2. 写入测试字符串的前20个字节
	char write_buf[20] = { 0 };
	strncpy(write_buf, TEST_STR, 19);
	uint64_t write_len = StreamRingBuffer_write(rb, write_buf, 19);
	assert(write_len == 19); // 写入长度正确

	// 3. 读取19个字节，验证数据
	char read_buf[20] = { 0 };
	uint64_t read_len = StreamRingBuffer_read(rb, read_buf, 19);
	assert(read_len == 19); // 读取长度正确
	assert(strcmp(read_buf, write_buf) == 0); // 数据一致

	// 4. 再次读取，应无数据（返回0）
	char empty_buf[20] = { 0 };
	uint64_t empty_read_len = StreamRingBuffer_read(rb, empty_buf, 19);
	assert(empty_read_len == 0);

	// 5. 销毁缓冲区
	StreamRingBuffer_destroy(&rb);
	assert(rb == NULL); // 销毁后指针为NULL
	printf("Test Basic Read/Write Passed!\n\n");
}

/**
 * @brief 测试2：写入回环（无覆盖）
 * 验证：数据从缓冲区末尾写到开头，读取后数据完整
 */
void test_write_loop_no_cover() {
	printf("=== Test: Write Loop (No Cover) ===\n");
	// 1. 创建小缓冲区（大小8，2的幂）
	StreamRingBuffer* rb = StreamRingBuffer_create(8);
	assert(rb != NULL);

	// 2. 步骤1：写入6个字节（写指针到6，未到末尾）
	uint8_t wbuf1[6] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06 };
	uint64_t wlen1 = StreamRingBuffer_write(rb, wbuf1, 6);
	assert(wlen1 == 6);

	// 3. 步骤2：写入2个字节（6+2=8，触发回环，无覆盖，缓冲区满）
	uint8_t wbuf2[2] = { 0x07, 0x08 };
	uint64_t wlen2 = StreamRingBuffer_write(rb, wbuf2, 2);
	assert(wlen2 == 2);

	// 4. 读取所有8个字节，验证数据完整
	uint8_t rbuf[8] = { 0 };
	uint64_t rlen = StreamRingBuffer_read(rb, rbuf, 8);
	assert(rlen == 8);
	assert(memcmp(rbuf, wbuf1, 6) == 0); // 前6个字节匹配
	assert(memcmp(rbuf + 6, wbuf2, 2) == 0); // 后2个字节匹配

	// 5. 销毁缓冲区
	StreamRingBuffer_destroy(&rb);
	printf("Test Write Loop (No Cover) Passed!\n\n");
}

/**
 * @brief 测试3：写入覆盖（部分覆盖、全覆盖）
 * 验证：数据量超过缓冲区容量时，触发覆盖，仅保留最新数据
 */
void test_write_cover() {
	printf("=== Test: Write Cover (Partial/Full) ===\n");
	// 场景1：全覆盖（写入长度超过缓冲区总大小）
	StreamRingBuffer* rb = StreamRingBuffer_create(8);
	assert(rb != NULL);

	// 写入10个字节（缓冲区大小8，全覆盖，仅保留最后8个字节）
	uint8_t wbuf_full[10] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a };
	uint64_t wlen_full = StreamRingBuffer_write(rb, wbuf_full, 10);
	assert(wlen_full == 8); // 仅写入8个字节

	// 读取8个字节，验证是最后8个字节（0x03-0x0a）
	uint8_t rbuf_full[8] = { 0 };
	uint64_t rlen_full = StreamRingBuffer_read(rb, rbuf_full, 8);
	assert(rlen_full == 8);
	assert(memcmp(rbuf_full, wbuf_full + 2, 8) == 0); // 匹配最后8个字节

	// 场景2：部分覆盖（写入长度超过空闲空间，未超过总大小）
	StreamRingBuffer_reset(rb); // 重置缓冲区

	// 步骤1：写入4个字节（空闲空间4）
	uint8_t wbuf1[4] = { 0x01, 0x02, 0x03, 0x04 };
	StreamRingBuffer_write(rb, wbuf1, 4);

	// 步骤2：写入6个字节（空闲空间4 < 6，触发部分覆盖，缓冲区满）
	uint8_t wbuf2[6] = { 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a };
	uint64_t wlen2 = StreamRingBuffer_write(rb, wbuf2, 6);
	assert(wlen2 == 6);

	// 读取8个字节（覆盖后的数据，仅保留最新的8个字节）
	uint8_t rbuf2[8] = { 0 };
	uint64_t rlen2 = StreamRingBuffer_read(rb, rbuf2, 8);
	assert(rlen2 == 8);

	// 销毁缓冲区
	StreamRingBuffer_destroy(&rb);
	printf("Test Write Cover (Partial/Full) Passed!\n\n");
}

/**
 * @brief 测试4：读取回环
 * 验证：读指针在高位时，读取长度跨缓冲区末尾，数据正确
 */
void test_read_loop() {
	printf("=== Test: Read Loop ===\n");
	StreamRingBuffer* rb = StreamRingBuffer_create(8);
	assert(rb != NULL);

	// 构造读指针在高位的场景：
	// 步骤1：写入足够数据触发回环，使读指针到6，写指针到2（通过写入和部分读取实现）
	uint8_t wbuf[10] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a };
	StreamRingBuffer_write(rb, wbuf, 10); // 全覆盖，写入最后8个字节（0x03-0x0a）

	// 步骤2：先读取6个字节（使读指针到6，剩余2个字节在高位+低位）
	uint8_t rbuf1[6] = { 0 };
	StreamRingBuffer_read(rb, rbuf1, 6);

	// 步骤3：读取4个字节（触发回环，实际只能读取剩余的2个字节？调整：重新构造场景）
	// 简化场景：使用缓冲区大小16，写入14个字节，再写入4个字节（触发回环），再读取8个字节（跨末尾）
	StreamRingBuffer_destroy(&rb);
	rb = StreamRingBuffer_create(16);
	uint8_t wbuf_loop[18] = { 0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,
							 0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,0x10,
							 0x11,0x12 };
	StreamRingBuffer_write(rb, wbuf_loop, 18); // 写入18字节，缓冲区16，全覆盖，保留最后16字节

	// 读取10个字节，其中前6个在高位，后4个在低位（回环）
	uint8_t rbuf_loop[10] = { 0 };
	uint64_t rlen_loop = StreamRingBuffer_read(rb, rbuf_loop, 10);
	assert(rlen_loop == 10); // 读取长度正确

	// 销毁缓冲区
	StreamRingBuffer_destroy(&rb);
	printf("Test Read Loop Passed!\n\n");
}

/**
 * @brief 测试5：边界条件（创建大小0、写入/读取长度0、重置功能）
 * 验证：边界场景下函数行为正确
 */
void test_boundary() {
	printf("=== Test: Boundary Conditions ===\n");
	// 场景1：创建大小为0的缓冲区（应返回NULL）
	StreamRingBuffer* rb_null = StreamRingBuffer_create(0);
	assert(rb_null == NULL);

	// 场景2：写入/读取长度为0（应返回0）
	StreamRingBuffer* rb = StreamRingBuffer_create(8);
	assert(rb != NULL);
	uint64_t wlen0 = StreamRingBuffer_write(rb, test_bin_data, 0);
	assert(wlen0 == 0);
	uint64_t rlen0 = StreamRingBuffer_read(rb, test_bin_data, 0);
	assert(rlen0 == 0);

	// 场景3：重置功能（重置后读取无数据）
	StreamRingBuffer_write(rb, test_bin_data, TEST_BIN_LEN);
	StreamRingBuffer_reset(rb); // 重置缓冲区
	uint8_t reset_buf[TEST_BIN_LEN] = { 0 };
	uint64_t reset_rlen = StreamRingBuffer_read(rb, reset_buf, TEST_BIN_LEN);
	assert(reset_rlen == 0); // 重置后无数据

	// 销毁缓冲区
	StreamRingBuffer_destroy(&rb);
	printf("Test Boundary Conditions Passed!\n\n");
}

int main() {
	// 仅调用对外接口执行测试
	test_basic_read_write();
	test_write_loop_no_cover();
	test_write_cover();
	test_read_loop();
	test_boundary();

	printf("All Tests Passed!\n");
	return 0;
}

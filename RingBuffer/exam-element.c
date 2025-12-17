#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// 假设 ringbuffer.h 已经包含在您的编译环境中
#include "include/ringbuffer.h"

// 辅助函数: 打印测试结果
static void print_test_result(const char* test_name, int success) {
	printf("Test: %s ... %s\n", test_name, success ? "**PASSED**" : "!!FAILED!!");
}

// 辅助函数: 打印环形缓冲区信息 (用于调试)
// static void print_ElementRingBuffer_info(const ElementRingBuffer* RB) {
//     printf("  Total Size: %llu, Mask: %llu, Element Size: %llu\n",
//            RB->Total_Size, RB->Mask, RB->Element_Size);
//     printf("  Read Index: %llu, Write Index: %llu\n",
//            RB->read_Index, RB->write_Index);
// }

// --- 测试用例 1: 创建与销毁 ---
void test_create_destroy() {
	printf("--- Running Test 1: Create & Destroy ---\n");
	uint64_t elem_size = sizeof(uint32_t);
	uint32_t num_elements = 10; // 目标容量, 实际会被调整

	ElementRingBuffer* rb = ElementRingBuffer_create(elem_size, num_elements);
	int success = 1;

	if (rb == NULL) {
		success = 0;
		printf("  Error: Creation failed.\n");
	}
	else {
		// 10个元素, 每个4字节, 总共40字节. 调整后最大2的幂是32字节 (40 < 64, 32 <= 40).
		// 如果调整函数 `ElementRingBuffer_adjust` 内部逻辑是向下取整到最大的2的幂:
		// 10 * 4 = 40. not_morethan_Powof2(40) 应该是 32. Mask = 31. Total_Size = 32.
		// 您的实现中，RealSize = 32. Mask = 31.
		if (rb->Total_Size != 32 || rb->Mask != 31 || rb->Element_Size != elem_size) {
			printf("  Error: Unexpected size or mask. Expected Total_Size=32, Mask=31, Got Total_Size=%llu, Mask=%llu\n", rb->Total_Size, rb->Mask);
			success = 0;
		}

		// 测试无效输入
		ElementRingBuffer* rb_invalid = ElementRingBuffer_create(0, 10);
		if (rb_invalid != NULL) {
			printf("  Error: Created with invalid element size (0).\n");
			ElementRingBuffer_destroy(&rb_invalid);
			success = 0;
		}

		ElementRingBuffer_destroy(&rb);
	}

	print_test_result("Create & Destroy", success);
}


// --- 测试用例 2: 基本写和读 (无回环) ---
void test_basic_write_read() {
	printf("--- Running Test 2: Basic Write & Read (No Wrap) ---\n");
	uint64_t elem_size = sizeof(uint32_t);
	uint32_t num_elements = 8; // 8 * 4 = 32. Total_Size=32. 可以存 32/4 = 8 个元素.
	ElementRingBuffer* rb = ElementRingBuffer_create(elem_size, num_elements);
	int success = 1;

	if (rb == NULL) {
		printf("  Error: Setup failed.\n");
		return;
	}

	uint32_t write_data[2] = { 0xDEADBEEF, 0xCAFEBABE };
	uint32_t read_data[2];

	// 1. 写入第一个元素
	uint64_t written = ElementRingBuffer_write(rb, &write_data[0], elem_size);
	if (written != elem_size) {
		printf("  Error: Write 1 failed. Wrote %llu instead of %llu.\n", written, elem_size);
		success = 0;
	}

	// 2. 写入第二个元素
	written = ElementRingBuffer_write(rb, &write_data[1], elem_size);
	if (written != elem_size) {
		printf("  Error: Write 2 failed. Wrote %llu instead of %llu.\n", written, elem_size);
		success = 0;
	}

	// 3. 读取第一个元素
	uint64_t read = ElementRingBuffer_read(rb, &read_data[0], elem_size);
	if (read != elem_size || read_data[0] != write_data[0]) {
		printf("  Error: Read 1 failed. Expected 0x%X, Got 0x%X.\n", write_data[0], read_data[0]);
		success = 0;
	}

	// 4. 读取第二个元素
	read = ElementRingBuffer_read(rb, &read_data[1], elem_size);
	if (read != elem_size || read_data[1] != write_data[1]) {
		printf("  Error: Read 2 failed. Expected 0x%X, Got 0x%X.\n", write_data[1], read_data[1]);
		success = 0;
	}

	// 5. 尝试读取空缓冲区
	read = ElementRingBuffer_read(rb, &read_data[0], elem_size);
	if (read != 0) {
		printf("  Error: Read from empty buffer should return 0, got %llu.\n", read);
		success = 0;
	}

	ElementRingBuffer_destroy(&rb);
	print_test_result("Basic Write & Read", success);
}

// --- 测试用例 3: 写入时回环 (Overwrite) ---
void test_wrap_and_overwrite() {
	printf("--- Running Test 3: Wrap & Overwrite ---\n");
	uint64_t elem_size = sizeof(uint16_t);
	uint32_t num_elements = 4; // 4 * 2 = 8. Total_Size=8. 可以存 8/2 = 4 个元素.
	ElementRingBuffer* rb = ElementRingBuffer_create(elem_size, num_elements); // Capacity: 8 bytes (4 elements)
	int success = 1;

	if (rb == NULL) {
		printf("  Error: Setup failed.\n");
		return;
	}

	uint16_t write_data[] = { 10, 20, 30, 40, 50, 60 }; // 6个元素
	uint16_t read_data;
	uint64_t len = elem_size;

	// 1. 写入 10, 20, 30, 40. (占满缓冲区)
	for (int i = 0; i < 4; i++) {
		ElementRingBuffer_write(rb, &write_data[i], len);
	}

	// 2. 写入 50 (发生回环, 覆盖 10)
	// 此时读指针应该从 0 移动到 len (2).
	ElementRingBuffer_write(rb, &write_data[4], len); // 50
	if (rb->read_Index != len) {
		printf("  Error: Read index after overwrite 1. Expected %llu, Got %llu.\n", len, rb->read_Index);
		success = 0;
	}

	// 3. 写入 60 (发生回环, 覆盖 20)
	// 此时读指针应该从 2 移动到 2 * len (4).
	ElementRingBuffer_write(rb, &write_data[5], len); // 60
	if (rb->read_Index != 2 * len) {
		printf("  Error: Read index after overwrite 2. Expected %llu, Got %llu.\n", 2 * len, rb->read_Index);
		success = 0;
	}

	// 4. 读取. 期望顺序: 30, 40, 50, 60
	uint16_t expected[] = { 30, 40, 50, 60 };
	for (int i = 0; i < 4; i++) {
		uint64_t read = ElementRingBuffer_read(rb, &read_data, len);
		if (read != len || read_data != expected[i]) {
			printf("  Error: Read #%d failed. Expected %u, Got %u.\n", i, expected[i], read_data);
			success = 0;
		}
	}

	ElementRingBuffer_destroy(&rb);
	print_test_result("Wrap & Overwrite", success);
}


// --- 测试用例 4: 读写回环 (跨越 Total_Size - 1) ---
void test_wrap_access() {
	printf("--- Running Test 4: Wrap Access (Cross Boundary) ---\n");
	uint64_t elem_size = 4; // 4 bytes
	uint32_t num_elements = 8; // Total_Size=32
	ElementRingBuffer* rb = ElementRingBuffer_create(elem_size, num_elements);
	int success = 1;

	if (rb == NULL) {
		printf("  Error: Setup failed.\n");
		return;
	}

	uint32_t w_val = 0xAA55AA55;
	uint32_t r_val;

	// 1. 写入 7 个元素 (7*4 = 28 bytes). write_Index = 28. read_Index = 0.
	for (int i = 0; i < 7; i++) {
		ElementRingBuffer_write(rb, &w_val, elem_size);
	}

	// 2. 读取 6 个元素 (6*4 = 24 bytes). read_Index = 24. write_Index = 28.
	for (int i = 0; i < 6; i++) {
		ElementRingBuffer_read(rb, &r_val, elem_size);
		if (r_val != w_val) { success = 0; }
	}

	// 3. 写入第 8 个元素. write_Index = 28. 缓冲区大小 32. 剩余 4 字节.
	// 写入后: write_Index = (28 + 4) & 31 = 0. 发生写回环.
	uint32_t w_val2 = 0xBBCCDDFF;
	ElementRingBuffer_write(rb, &w_val2, elem_size); // write_Index = 0
	if (rb->write_Index != 0) {
		printf("  Error: Write index after wrap. Expected 0, Got %llu.\n", rb->write_Index);
		success = 0;
	}

	// 4. 读取第 7 个元素. read_Index = 24.
	ElementRingBuffer_read(rb, &r_val, elem_size); // read_Index = 28
	if (r_val != w_val) {
		printf("  Error: Read before wrap failed. Expected 0x%X, Got 0x%X.\n", w_val, r_val);
		success = 0;
	}

	// 5. 读取第 8 个元素. read_Index = 28. 跨越 32 边界回环到 0.
	// 读取后: read_Index = (28 + 4) & 31 = 0. 发生读回环.
	ElementRingBuffer_read(rb, &r_val, elem_size); // read_Index = 0
	if (r_val != w_val2) {
		printf("  Error: Read after wrap failed. Expected 0x%X, Got 0x%X.\n", w_val2, r_val);
		success = 0;
	}

	ElementRingBuffer_destroy(&rb);
	print_test_result("Wrap Access (Cross Boundary)", success);
}

// --- 测试用例 5: 重置 ---
void test_reset() {
	printf("--- Running Test 5: Reset ---\n");
	uint64_t elem_size = 4;
	uint32_t num_elements = 8;
	ElementRingBuffer* rb = ElementRingBuffer_create(elem_size, num_elements);
	int success = 1;

	if (rb == NULL) {
		printf("  Error: Setup failed.\n");
		return;
	}

	uint32_t w_val = 1;
	ElementRingBuffer_write(rb, &w_val, elem_size);
	ElementRingBuffer_write(rb, &w_val, elem_size);

	if (rb->read_Index == 0 && rb->write_Index == 2 * elem_size) {
		ElementRingBuffer_reset(rb);
		if (rb->read_Index != 0 || rb->write_Index != 0) {
			printf("  Error: Indices not reset to 0.\n");
			success = 0;
		}
	}
	else {
		printf("  Error: Initial state not as expected (r:%llu, w:%llu).\n", rb->read_Index, rb->write_Index);
		success = 0;
	}

	ElementRingBuffer_destroy(&rb);
	print_test_result("Reset", success);
}


int main() {
	printf("==========================================\n");
	printf(" ElementRingBuffer Unit Tests\n");
	printf("==========================================\n");

	test_create_destroy();
	printf("---\n");
	test_basic_write_read();
	printf("---\n");
	test_wrap_and_overwrite();
	printf("---\n");
	test_wrap_access();
	printf("---\n");
	test_reset();

	printf("==========================================\n");

	return 0;
}
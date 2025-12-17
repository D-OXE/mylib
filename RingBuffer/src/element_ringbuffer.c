#include "../include/ringbuffer.h"
#include <stdlib.h>
#include <string.h>

// #define SAFE_MIN(x, y)  {\
	typeof(x) _x = (x); \
	typeof(y) _y = (y); \
    _x < _y ? _x : _y; \
}

//////////////////////////////////////////////
// static 方法
/**
 *@brief 将输入调整成不大于 input的最大的2的幂
 *
 * @param input
 * @return uint64_t
 */
static inline uint64_t not_morethan_Powof2(uint64_t input) {
	if (input == 0) {
		return 0;  // 0 没有 2 的幂，根据需求返回 0
	}

	// 将最高位的 1 之后的所有位都置为 1
	input |= input >> 1;
	input |= input >> 2;
	input |= input >> 4;
	input |= input >> 8;
	input |= input >> 16;
	input |= input >> 32;

	return input - (input >> 1);
}

/**
 *@brief 调整内存块的大小到2的幂.
 *	元素原始大小是绝对优先. 因此调整函数是调整整体的大小, 不是调整单个元素缓冲区的大小.
 */
static inline uint64_t RingBuffer_adjust(uint64_t Buff_Size) {
	uint64_t Realsize = not_morethan_Powof2(Buff_Size);
	return Realsize;
}
/**
 *@brief 返回没使用的缓冲区字节数
 *
 * @param RB
 * @return uint64_t
 */
static inline uint64_t ElementRingBuffer_unused(const ElementRingBuffer* RB) {
	return RB->Total_Size - RB->Count;
}

/**
 *@brief 返回使用的缓冲区字节数
 *
 * @param RB
 * @return uint64_t
 */
static inline uint64_t ElementRingBuffer_used(const ElementRingBuffer* RB) {
	return RB->Count;
}

static inline int ElementRingBuffer_check_input(const ElementRingBuffer* RB, const uint64_t len) {
	return RB->Element_Size == len ? 0 : -1;
}
//////////////////////////////////////////////
// 对外API 
// uint64_t ElementRingBuffer_Capacity_Bytes(const ElementRingBuffer* RB) {
// 	return RB->Mask + 1;
// }

ElementRingBuffer* ElementRingBuffer_create(const uint64_t Single_Size, const uint32_t Element_Number) {
	ElementRingBuffer* pElementRingBuffer = NULL;
	if (Single_Size == 0 || Element_Number == 0) {
		goto exit;
	}

	uint64_t RealSize = 0;

	pElementRingBuffer = (ElementRingBuffer*)malloc(sizeof(ElementRingBuffer));
	if (pElementRingBuffer == NULL) {
		goto exit;
	}

	// 调整总字节数
	RealSize = RingBuffer_adjust(Single_Size * Element_Number);	// 调整大小到2的幂
	pElementRingBuffer->p_Data = (uint8_t*)malloc(RealSize);
	if (pElementRingBuffer->p_Data == NULL) {
		free(pElementRingBuffer);
		pElementRingBuffer = NULL;
		goto exit;
	}
	memset(pElementRingBuffer->p_Data, 0xf0, RealSize); // 不是很必要
	pElementRingBuffer->Element_Size = Single_Size;
	pElementRingBuffer->read_Index = 0;
	pElementRingBuffer->write_Index = 0;
	pElementRingBuffer->Mask = RealSize - 1;
	pElementRingBuffer->Total_Size = RealSize;
	pElementRingBuffer->Count = 0; // 初始化为 0
exit:
	return pElementRingBuffer;
}

uint64_t ElementRingBuffer_write(ElementRingBuffer* RB, const void* data, uint64_t len) {
	// 先检查输入.
	if (!RB || !data || (len == 0)) {
		return 0;	// 数据写入量0
	}
	if (ElementRingBuffer_check_input(RB, len) == -1) {
		return 0;
	}

	uint64_t Free_Space = ElementRingBuffer_unused(RB);
	// 如果没有足够空间，丢弃最老的数据
	if (Free_Space < len) {
		// 需要丢弃数据来腾出空间
		RB->read_Index = (RB->read_Index + len) & RB->Mask;
		// 【✅ 新增：由于丢弃了数据，Count 也要对应减少 len】
		RB->Count -= len;
	}
	
	uint64_t Off_Set = RB->write_Index;
	// 是否回环?
	if (Off_Set + len > RB->Total_Size) {
		uint64_t Frist = RB->Total_Size - Off_Set;
		uint64_t Second = len - Frist;
		// 写入
		memcpy(RB->p_Data + Off_Set, data, Frist);
		memcpy(RB->p_Data, (const uint8_t*)data + Frist, Second);
	}
	else {
		memcpy(RB->p_Data + Off_Set, data, len);
	}


	// 更新写指针
	RB->write_Index = (len + RB->write_Index) & RB->Mask;
	// 【✅ 新增：更新计数器】
	RB->Count += len;
	__sync_synchronize();
	return len;
}

uint64_t ElementRingBuffer_read(ElementRingBuffer* RB, void* data, uint64_t len) {
	if (!RB || !data || (len == 0)) {
		return 0;	// 数据写入量0
	}
	if (ElementRingBuffer_check_input(RB, len) == -1) {
		return 0;
	}

	uint64_t Use_Space = ElementRingBuffer_used(RB);
	// 是否有足够数据可读
	if (Use_Space < len) {
		return 0;   // 数据不足
	}

	uint64_t Off_Set = RB->read_Index;

	// 是否回环?
	if (Off_Set + len > RB->Total_Size) {
		uint64_t Frist = RB->Total_Size - Off_Set;
		uint64_t Second = len - Frist;
		// 写入
		memcpy(data, RB->p_Data + Off_Set, Frist);
		memcpy((uint8_t*)data + Frist, RB->p_Data, Second);
	}
	else {
		memcpy(data, RB->p_Data + Off_Set, len);
	}
	// 更新读指针
	RB->read_Index = (len + RB->read_Index) & RB->Mask;
	// 【✅ 新增：更新计数器】
    RB->Count -= len;
	__sync_synchronize();
	return len;
}


void ElementRingBuffer_destroy(ElementRingBuffer** pbuffer) {
	if (!pbuffer || !*pbuffer) {
		return;
	}
	free((*pbuffer)->p_Data);
	(*pbuffer)->p_Data = NULL;
	free(*pbuffer);
	*pbuffer = NULL;
}

void ElementRingBuffer_reset(ElementRingBuffer* RB) {
	if (!RB) {
		return;
	}
	RB->read_Index = 0;
	RB->write_Index = 0;
	RB->Count = 0;
}
#include "../include/ringbuffer.h"
#include <stdlib.h>
#include <string.h>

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
		return 0;  										// 0 没有 2 的幂，根据需求返回 0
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
static inline uint64_t StreamRingBuffer_unused(const StreamRingBuffer* RB) {
	return RB->Total_Size - RB->Count;
}

/**
 *@brief 返回使用的缓冲区字节数
 *
 * @param RB
 * @return uint64_t
 */
static inline uint64_t StreamRingBuffer_used(const StreamRingBuffer* RB) {
	return RB->Count;
}


StreamRingBuffer* StreamRingBuffer_create(const uint64_t Buff_Size) {
	StreamRingBuffer* pStreamRingBuffer = NULL;
	if (Buff_Size == 0) {
		goto exit;
	}

	uint64_t RealSize = 0;

	pStreamRingBuffer = (StreamRingBuffer*)malloc(sizeof(StreamRingBuffer));
	if (pStreamRingBuffer == NULL) {
		goto exit;
	}

	// 调整总字节数到2 的幂.
	RealSize = RingBuffer_adjust(Buff_Size);				// 调整大小到2的幂
	pStreamRingBuffer->p_Data = (uint8_t*)malloc(RealSize);
	if (pStreamRingBuffer->p_Data == NULL) {
		free(pStreamRingBuffer);
		pStreamRingBuffer = NULL;
		goto exit;
	}
	memset(pStreamRingBuffer->p_Data, 0xf0, RealSize); 		// 不是很必要
	pStreamRingBuffer->read_Index = 0;
	pStreamRingBuffer->write_Index = 0;
	pStreamRingBuffer->Mask = RealSize - 1;
	pStreamRingBuffer->Total_Size = RealSize;
	pStreamRingBuffer->Count = 0; 							// 初始化为 0, 流式缓冲区使用的实际字节数, 不会超过RealSize
exit:
	return pStreamRingBuffer;
}


uint64_t StreamRingBuffer_write(StreamRingBuffer* RB, const void* data, uint64_t len) {
	if (!RB || !data || (len == 0)) {						// 先检查输入. 是否有效.
		return 0;											// 数据写入量0
	}

	uint64_t First_Block, Second_Block, write_Len;
	uint8_t* pWrite_Position;

	uint64_t Free_Space = StreamRingBuffer_unused(RB);
	uint64_t Off_Set = RB->write_Index;						// 写的位置

	// 记录开始写入的位置之后, 判断发生怎样的写入, 写完之后, 再更新count和读写指针的位置.
	// 而不是一开始就先把各种标记写好, 因为一旦发生错误, 指针的索引之类记录属性还是变了, 但是内容却无效.
	// 先确定是否发生全覆盖, 因为涉及是否移动读指针移动.
	if (len >= RB->Total_Size) {							// 全覆盖, 写最后Total_Size个
		Off_Set = (RB->write_Index + len) & RB->Mask;
		write_Len = RB->Total_Size;				// 只写一个缓冲区的大小此时

		First_Block = RB->Total_Size - Off_Set;
		Second_Block = Off_Set;

		pWrite_Position = data + (len - RB->Total_Size);
		memcpy(RB->p_Data + Off_Set, pWrite_Position, First_Block);
		memcpy(RB->p_Data, pWrite_Position + First_Block, Second_Block);

		// 写入之后再修改记录信息
		RB->write_Index = Off_Set;
		RB->read_Index = Off_Set;
		RB->Count = RB->Total_Size;
		__sync_synchronize();
		return write_Len;
	}

	if (len > (RB->Total_Size - Off_Set)) {					// 只要大于, 就回环.
		if (Free_Space > len) {								// 只回环, 不覆盖
			First_Block = RB->Total_Size - Off_Set;								// 全部写入
			Second_Block = len - First_Block;								// 0
			pWrite_Position = data;
			write_Len = len;

			// 执行写入
			memcpy(RB->p_Data + Off_Set, pWrite_Position, First_Block);
			memcpy(RB->p_Data, pWrite_Position + First_Block, Second_Block);

			// 写入之后再修改记录信息
			RB->write_Index = (RB->write_Index + len) & RB->Mask;
			RB->Count += len;

			__sync_synchronize();
			return write_Len;
		}
		else {												// 回环, 且覆盖一部分数据
			// 回环且覆盖一部分数据, 但不是覆盖全部的数据
			First_Block = RB->Total_Size - Off_Set;
			Second_Block = len - First_Block;
			pWrite_Position = data;
			write_Len = len;

			memcpy(RB->p_Data + Off_Set, pWrite_Position, First_Block);
			memcpy(RB->p_Data, pWrite_Position + First_Block, Second_Block);

			RB->write_Index = (RB->write_Index + len) & RB->Mask;
			RB->read_Index = RB->write_Index;				// 区别在于更新读指针 
			RB->Count = RB->Total_Size;

			__sync_synchronize();
			return write_Len;
		}
	}
	else {														// 不回环, 不覆盖
		if (Free_Space > len) {
			First_Block = len;
			Second_Block = 0;
			pWrite_Position = data;
			write_Len = len;

			memcpy(RB->p_Data + Off_Set, pWrite_Position, First_Block);

			RB->write_Index = (RB->write_Index + len) & RB->Mask;
			RB->Count += len;
			__sync_synchronize();
			return write_Len;
		}
		else {														// 覆盖
			First_Block = len;
			Second_Block = 0;
			pWrite_Position = data;
			write_Len = len;

			memcpy(RB->p_Data + Off_Set, pWrite_Position, First_Block);

			RB->write_Index = (RB->write_Index + len) & RB->Mask;
			RB->read_Index = RB->write_Index;
			RB->Count = RB->Total_Size;
			__sync_synchronize();
			return write_Len;
		}
	}
}

uint64_t StreamRingBuffer_read(StreamRingBuffer* RB, void* data, uint64_t len) {
	if (!RB || !data || (len == 0)) {						// 先检查输入. 是否有效.
		return 0;											// 数据写入量0
	}

	uint64_t First_Block, Second_Block, read_Len;
	uint8_t* pRead_Position;

	uint64_t Use_Space = StreamRingBuffer_used(RB);			// 这里就是Count
	uint64_t Off_Set = RB->read_Index;						// 读的位置

	if (len > Use_Space) {									// 超过了 就只读已经存在的部分
		len = Use_Space;
	}

	// 读取操作直接根据读写指针的相对位置判断是否可能会回环, 比写操作哼方便判断
	if (RB->read_Index < RB->write_Index) {					// 一定不回环, 因为读指针在写指针更低的地址处
		First_Block = len;
		Second_Block = 0;
		read_Len = len;

		pRead_Position = RB->p_Data + Off_Set;
		memcpy((uint8_t*)data, pRead_Position, First_Block);

		RB->read_Index = (RB->read_Index + len) & RB->Mask;
		RB->Count -= read_Len;
		__sync_synchronize();
		return read_Len;
	}
	else {													// 写指针在低地址位, 可能回环, 取决于读取数量
		if (len <= RB->Total_Size - Off_Set) {				// 读取的少, 不回环.
			First_Block = len;
			Second_Block = 0;
			read_Len = len;

			pRead_Position = RB->p_Data + Off_Set;
			memcpy((uint8_t*)data, pRead_Position, First_Block);

			RB->read_Index = (RB->read_Index + len) & RB->Mask;
			RB->Count -= read_Len;
			__sync_synchronize();
			return read_Len;
		}
		else{												// 读的多, 回环了
			First_Block = RB->Total_Size - Off_Set;
			Second_Block = len - First_Block;
			read_Len = len;

			pRead_Position = RB->p_Data + Off_Set;
			memcpy((uint8_t*)data, pRead_Position, First_Block);
			memcpy((uint8_t*)data + First_Block, RB->p_Data, Second_Block);

			RB->read_Index = (RB->read_Index + len) & RB->Mask;
			RB->Count -= read_Len;
			__sync_synchronize();
			return read_Len;
		}
	}
}


void StreamRingBuffer_destroy(StreamRingBuffer** pbuffer) {
	if (!pbuffer || !*pbuffer) {
		return;
	}
	free((*pbuffer)->p_Data);
	(*pbuffer)->p_Data = NULL;
	free(*pbuffer);
	*pbuffer = NULL;
}

void StreamRingBuffer_reset(StreamRingBuffer* RB) {
	if (!RB) {
		return;
	}
	RB->read_Index = 0;
	RB->write_Index = 0;
	RB->Count = 0;
}
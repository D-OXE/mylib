#pragma once 

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/**
 *@brief 读写索引, 缓冲区大小, 掩码, 起始地址.
 *	不高并发
 */
typedef struct _ElementRingBuffer_element
{
	uint8_t* p_Data;
	uint64_t read_Index;
	uint64_t write_Index;
	uint64_t Element_Size; 	// 单个大小
	uint64_t Mask;			// 可以表示总大小(+1就是总大小), 因此size含义有出入
	uint64_t Total_Size;	// Mask + 1
	// 【✅ 新增：用于跟踪已写入/已使用字节数的计数器】
	uint64_t Count;
} ElementRingBuffer;

////////////////////////////////////////////
// 对外API 
/**
 *@brief 返回一个创建好的缓冲区指针.
 *
 * @param single_size 单个元素大小
 * @param ele_number 元素个数
 * @return void* 缓冲区内存地址
 */
ElementRingBuffer* ElementRingBuffer_create(const uint64_t Single_Size, const uint32_t Element_Number);

/**
 *@brief 将data中的内容写入RB中, 写入数据应控制与分配时的元素大小一致.
 *		空间不足时, 丢弃最早的数据, 并更新读/写索引.
 * @param RB
 * @param data
 * @param len
 * @return uint64_t 返回写入数据量
 */
uint64_t ElementRingBuffer_write(ElementRingBuffer* RB, const void* data, uint64_t len);

/**
 *@brief 将RB中的数据读取一份单元素大小的数据到data中
 *
 * @param RB
 * @param data
 * @param len
 * @return uint64_t
 */
uint64_t ElementRingBuffer_read(ElementRingBuffer* RB, void* data, uint64_t len);


/**
 *@brief 销毁环形缓冲区
 *
 * @param pbuffer
 */
void ElementRingBuffer_destroy(ElementRingBuffer** pbuffer);


/**
 *@brief 读写指针重新置零, 使用计数器归零
 *
 * @param RB
 */
void ElementRingBuffer_reset(ElementRingBuffer* RB);


//////////////////////////////////////////////////////////////////////////////////////////////////

/**
 *@brief 流式缓冲区
 * 
 */
typedef struct _ElementRingBuffer_stream
{
	uint8_t* p_Data;
	uint64_t read_Index;
	uint64_t write_Index;
	uint64_t Mask;			// 可以表示总大小(+1就是总大小), 因此size含义有出入
	uint64_t Total_Size;	// Mask + 1
	uint64_t Count;
} StreamRingBuffer;


/**
 *@brief 创建流式缓冲区, 只输入大小, 自动调整为小于这个值的最大2的幂
 * 
 * @param Buff_Size 
 * @return StreamRingBuffer* 
 */
StreamRingBuffer* StreamRingBuffer_create(const uint64_t Buff_Size);

/**
 *@brief 写一个len长度的data进入RB中
 * 
 * @param RB 
 * @param data 
 * @param len 
 * @return uint64_t 
 */
uint64_t StreamRingBuffer_write(StreamRingBuffer* RB, const void* data, uint64_t len);


uint64_t StreamRingBuffer_read(StreamRingBuffer* RB, void* data, uint64_t len);

/**
 *@brief 销毁环形缓冲区
 *
 * @param pbuffer
 */
void StreamRingBuffer_destroy(StreamRingBuffer** pbuffer);

/**
 *@brief 读写指针重新置零, 使用计数器归零
 *
 * @param RB
 */
void StreamRingBuffer_reset(StreamRingBuffer* RB);
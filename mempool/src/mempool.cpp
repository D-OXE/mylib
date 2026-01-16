#include "../include/mempool.h"
#include <iostream>
#include <stdint.h>

using namespace utils;

mempool::mempool(size_t size, size_t num) :
	Head_Block(nullptr),
	Free_List(nullptr),
	Block_Size(std::max(size, sizeof(void*))),
	Block_Num(num),
	Free_Count(num)
{
	this->Head_Block = malloc(Block_Size * Block_Num);
	if (this->Head_Block == nullptr) {
		std::cerr << "Memory allocation failed in mempool constructor\n";
		exit(EXIT_FAILURE);
	}

	this->Free_List = Head_Block;
	uint8_t* ptr = (uint8_t*)this->Head_Block;
	void** current;
	// 初始化空闲列表
	for (int i = 0; i < this->Block_Num - 1; ++i) {
		current = (void**)(ptr);	// 每次只更新了ptr, 没有更新current, 所以在这里更新一下.
		*current = ptr + Block_Size;	// 存下一个块地址
		ptr += Block_Size;
	}

	*((void**)ptr) = nullptr;		// 最后一个块指向空
}

mempool::~mempool()
{
	free(this->Head_Block);
	this->Head_Block = nullptr;
	this->Free_List = nullptr;
}

void* mempool::alloc()
{
	std::lock_guard<std::mutex> lock(this->Mtx);
	if (this->Free_List == nullptr) {
		return nullptr;	// 内存池耗尽
	}

	void* block = this->Free_List;
	this->Free_List = *((void**)this->Free_List);	// 更新空闲列表头指针
	--this->Free_Count;
	return block;
}

void mempool::release(void* ptr)
{
	if (ptr == nullptr) {
		std::cerr << "[mempool] this is a nullptr...\n";
		return ;
	}

	std::lock_guard<std::mutex> lock(Mtx);

	// 校验ptr是否属于当前内存池（核心安全检查）
	uint8_t* ptr_byte = (uint8_t*)(ptr);
	uint8_t* head_byte = (uint8_t*)(this->Head_Block);
	bool is_valid = (ptr_byte >= head_byte) &&
		(ptr_byte < head_byte + this->Block_Size * this->Block_Num) &&
		((ptr_byte - head_byte) % this->Block_Size == 0);

	if (!is_valid) {
		std::cerr << "[mempool] invalid pointer, not belongs to this mempool!\n";
		return ;
	}

	// 将释放的块重新加入空闲链表头
	*reinterpret_cast<void**>(ptr) = Free_List;
	Free_List = ptr;
	++this->Free_Count;
}

size_t mempool::Free_Blocks()
{
	std::lock_guard<std::mutex> lock(this->Mtx);
	return this->Free_Count;
}
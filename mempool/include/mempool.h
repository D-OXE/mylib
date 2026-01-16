#pragma once

#include <mutex>
#include <stdlib.h>

namespace utils {

	class mempool
	{
	public:
		mempool(size_t size, size_t num);
		~mempool();

		void* alloc();
		void release(void *ptr);
		size_t Free_Blocks();


		mempool(const mempool&) = delete;
		mempool& operator=(const mempool&) = delete;

	private:

		void* Head_Block;
		void* Free_List;
		std::mutex Mtx;
		size_t Block_Size;
		size_t Block_Num;
		size_t Free_Count;
	};
}

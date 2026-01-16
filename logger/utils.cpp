// utils.cpp: 定义应用程序的入口点。
//

#include "utils.h"
#include <vector>
#include <assert.h>
#include <thread>


static utils::Logger mylogger("test.log");

void worker_thread(int id) {
    for (int i = 0; i < 5; ++i) {
        std::string msg = "Thread " + std::to_string(id) + " - log entry " + std::to_string(i);

        if (i % 3 == 0) {
            mylogger.info(msg);
        }
        else if (i % 3 == 1) {
            mylogger.warn(msg);
        }
        else {
            mylogger.error(msg, __FILE__, __LINE__, __func__);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
}


int main()
{
	std::cout << "Starting logger test...\n";
	mylogger.info("Main thread: Logger test started");

	// 创建多个线程并发写日志
	const int num_threads = 3;
	std::vector<std::thread> threads;

	for (int i = 0; i < num_threads; ++i) {
		threads.emplace_back(worker_thread, i);
	}

	// 等待所有线程结束
	for (auto& t : threads) {
		if (t.joinable()) {
			t.join();
		}
	}

	mylogger.info("Main thread: All threads finished. Test completed.");
	std::cout << "Test finished. Check 'test_log.log' for output.\n";

	return 0;
}

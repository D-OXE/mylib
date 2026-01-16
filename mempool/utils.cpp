// utils.cpp: 定义应用程序的入口点。
//

#include "utils.h"
#include <vector>
#include <assert.h>
#include <thread>


struct TestObj {
    int x, y;
    TestObj(int a, int b) : x(a), y(b) {}
    
};

int main()
{
    std::cout << "Running mempool tests...\n";

    // Test 1: Basic alloc/release
    utils::mempool pool(sizeof(TestObj), 3);

    void* p1 = pool.alloc();
    void* p2 = pool.alloc();
    void* p3 = pool.alloc();

    assert(p1 && p2 && p3);
    assert(pool.alloc() == nullptr); // pool full

    pool.release(p2);
    void* p4 = pool.alloc();
    assert(p4 == p2); // should reuse p2

    pool.release(p1);
    pool.release(p3);
    pool.release(p4);

    assert(pool.Free_Blocks() == 3);
    std::cout << "Basic functionality OK\n";

    // Test 2: Invalid pointer detection
    int dummy;
    pool.release(&dummy); // should print error but not crash
    std::cout << "Invalid pointer handling OK\n";

    // Test 3: Thread safety
    const int N = 1000;
    std::vector<std::thread> threads;

    for (int t = 0; t < 4; ++t) {
        threads.emplace_back([&pool, N]() {
            for (int i = 0; i < N; ++i) {
                void* p = pool.alloc();
                if (p) pool.release(p);
            }
            });
    }

    for (auto& th : threads) th.join();
    std::cout << "Thread safety OK\n";

    // Test 4: Placement new
    void* raw = pool.alloc();
    TestObj* obj = new (raw) TestObj(10, 20);
    assert(obj->x == 10 && obj->y == 20);
    //obj->～TestObj();
    pool.release(raw);
    std::cout << "Placement new OK\n";

    std::cout << "All tests passed!\n";
    return 0;
}

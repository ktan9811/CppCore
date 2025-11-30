#include <stdio.h>
#include <list>
#include <stdint.h>

#define CACHE_LINE_SIZE 64
#define CACHE_WAY 8

struct DATA {
	uint32_t tag;
	uint32_t debugNumber;
};

uint32_t accessCache(uint32_t tag, uint32_t debugNumber) {
	static std::list<DATA> cacheHash[64];
	unsigned int hashIdx = (tag >> 6) % CACHE_LINE_SIZE;
	for (auto it = cacheHash[hashIdx].begin(); it != cacheHash[hashIdx].end(); ++it) {
		if (it->tag == tag) {
			printf("[HIT]  Addr: %u (Set: %u)\n", tag, hashIdx);
			return 1;
		}
	}

	printf("[MISS] Addr: %u (Set: %u) -> Insert\n", tag, hashIdx);
	DATA curData;
	curData.tag = tag;
	curData.debugNumber = debugNumber;
	cacheHash[hashIdx].push_front(curData);
	if (cacheHash[hashIdx].size() > 8) {
		printf("       [Eviction] Set %u is full! Popping back.\n", hashIdx);
		cacheHash[hashIdx].pop_back();
	}
	return 0;
};

void CacheMissCounter(uint32_t startAddr, uint32_t size, uint32_t debugNumber) {
	// counting cache miss match
	uint32_t curAddr = (startAddr >> 6) << 6;
	uint32_t endAddr = startAddr + size;

	printf("\n--- Request: Start %u, Size %u (End %u) ---\n", startAddr, size, endAddr);

	while (curAddr < endAddr) {
		accessCache(curAddr, debugNumber);
		curAddr += CACHE_LINE_SIZE;
	}
};


int main() {
    printf("=== 1. Real Stack Memory Test ===\n");
    int a = 10;
    int b = 20;
    int c = 30; // 보통 스택 변수는 주소가 연속적임

    uint32_t addrA = (uint32_t)(uintptr_t)&a;
    uint32_t addrB = (uint32_t)(uintptr_t)&b;
    uint32_t addrC = (uint32_t)(uintptr_t)&c;

    printf("Address of a: %u\n", addrA);
    printf("Address of b: %u\n", addrB);

    CacheMissCounter(addrA, sizeof(int), 101);

    CacheMissCounter(addrA, sizeof(int), 102);

    CacheMissCounter(addrB, sizeof(int), 103);


    printf("\n=== 2. Straddling Test (Boundary Check) ===\n");
    CacheMissCounter(62, 4, 999);

    printf("\n=== 3. Eviction Test (Way > 8) ===\n");

    for (int i = 0; i < 9; ++i) {
        uint32_t targetAddr = i * (CACHE_LINE_SIZE * CACHE_LINE_SIZE);
        CacheMissCounter(targetAddr, 4, i);
    }

    // 맨 처음 넣었던 0번지 다시 접근 -> 이미 밀려나서 MISS 떠야 함
    printf("--- Checking first data again ---\n");
    CacheMissCounter(0, 4, 9999);

    return 0;
}
#ifndef CLIENTIDGENERATOR_H
#define CLIENTIDGENERATOR_H

#include <atomic>
#include <cstdint>

class ClientIdGenerator
{
public:
    ClientIdGenerator();
    ~ClientIdGenerator();

public:
    static uint32_t generate() {
        return s_nextId.fetch_add(1, std::memory_order_relaxed);
    }

private:
    static std::atomic<uint32_t> s_nextId;
};

#endif // CLIENTIDGENERATOR_H

#include "clientidgenerator.h"

std::atomic<uint32_t> ClientIdGenerator::s_nextId{1};

ClientIdGenerator::ClientIdGenerator()
{

}

ClientIdGenerator::~ClientIdGenerator()
{

}

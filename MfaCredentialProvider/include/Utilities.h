#pragma once
#define _ITERATOR_DEBUG_LEVEL 0

#include <string>
#include <stdexcept>

class Utilities
{
public:
    static void SplitUsernameAndDomain(
        const std::wstring& input,
        std::wstring& outDomain,
        std::wstring& outUsername);
    static bool ResolveUserSid(const std::wstring& username, std::wstring& outSid);
    
    static uint64_t GetUnixTime();
};

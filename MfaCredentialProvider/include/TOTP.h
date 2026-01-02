#pragma once
#include <intsafe.h>
#include <vector>
#include <string>
#include "Utilities.h"

class TOTP
{
public:
    explicit TOTP(const std::vector<BYTE>& secret);

    bool Verify(
        const std::wstring& otp,
        int timestepSeconds = 30,
        int window = 1);

private:
    std::vector<BYTE> _secret;

    uint32_t GenerateCode(uint64_t counter);
};

#pragma once

#include <intsafe.h>
#include <string>
#include <vector>

struct UserRecord
{
    std::wstring Sid;
    bool Enabled = false;
    std::vector<BYTE> EncryptedSecret;
};

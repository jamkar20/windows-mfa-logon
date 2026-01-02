#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "Models.h"

class RegistryHelper
{
public:
    static bool ReadBinary(
        HKEY root,
        const std::wstring& subKey,
        const std::wstring& valueName,
        std::vector<BYTE>& outData);

    static bool ReadDword(
        HKEY root,
        const std::wstring& subKey,
        const std::wstring& valueName,
        DWORD& outValue);

    static bool LoadUser(
        const std::wstring& sid,
        UserRecord& outRecord);

    static bool DecryptSecret(
        const std::vector<BYTE>& encrypted,
        std::vector<BYTE>& decrypted);
};

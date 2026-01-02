#include "RegistryHelper.h"
#include <wincrypt.h>

#pragma comment(lib, "crypt32.lib")

static const wchar_t* MFA_BASE_PATH =
    L"SOFTWARE\\WindowsMfaLogon\\Users";

bool RegistryHelper::ReadBinary(
    HKEY root,
    const std::wstring& subKey,
    const std::wstring& valueName,
    std::vector<BYTE>& outData)
{
    HKEY hKey;
    if (RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;

    DWORD size = 0;
    DWORD type = 0;

    if (RegQueryValueExW(
            hKey, valueName.c_str(), nullptr, &type, nullptr, &size) != ERROR_SUCCESS ||
        type != REG_BINARY)
    {
        RegCloseKey(hKey);
        return false;
    }

    outData.resize(size);
    bool ok = RegQueryValueExW(
                  hKey,
                  valueName.c_str(),
                  nullptr,
                  nullptr,
                  outData.data(),
                  &size) == ERROR_SUCCESS;

    RegCloseKey(hKey);
    return ok;
}

bool RegistryHelper::ReadDword(
    HKEY root,
    const std::wstring& subKey,
    const std::wstring& valueName,
    DWORD& outValue)
{
    HKEY hKey;
    if (RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;

    DWORD type = 0;
    DWORD size = sizeof(DWORD);

    bool ok = RegQueryValueExW(
                  hKey,
                  valueName.c_str(),
                  nullptr,
                  &type,
                  reinterpret_cast<BYTE*>(&outValue),
                  &size) == ERROR_SUCCESS &&
              type == REG_DWORD;

    RegCloseKey(hKey);
    return ok;
}

bool RegistryHelper::LoadUser(
    const std::wstring& sid,
    UserRecord& outRecord)
{
    std::wstring path = std::wstring(MFA_BASE_PATH) + L"\\" + sid;

    DWORD enabled = 0;
    std::vector<BYTE> secret;

    if (!ReadDword(HKEY_LOCAL_MACHINE, path, L"Enabled", enabled))
        return false;

    if (!ReadBinary(HKEY_LOCAL_MACHINE, path, L"Secret", secret))
        return false;

    outRecord.Sid = sid;
    outRecord.Enabled = (enabled == 1);
    outRecord.EncryptedSecret = secret;

    return true;
}

bool RegistryHelper::DecryptSecret(
    const std::vector<BYTE>& encrypted,
    std::vector<BYTE>& decrypted)
{
    DATA_BLOB in{};
    DATA_BLOB out{};

    in.pbData = const_cast<BYTE*>(encrypted.data());
    in.cbData = static_cast<DWORD>(encrypted.size());

    if (!CryptUnprotectData(
            &in,
            nullptr,
            nullptr,
            nullptr,
            nullptr,
            0,
            &out))
        return false;

    decrypted.assign(out.pbData, out.pbData + out.cbData);
    LocalFree(out.pbData);

    return true;
}

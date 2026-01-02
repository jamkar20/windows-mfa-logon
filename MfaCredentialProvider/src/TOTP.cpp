#include "TOTP.h"
#include <windows.h>
#include <bcrypt.h>

#pragma comment(lib, "bcrypt.lib")



TOTP::TOTP(const std::vector<BYTE>& secret)
    : _secret(secret)
{
}

uint32_t TOTP::GenerateCode(uint64_t counter)
{
    BYTE counterBytes[8];
    for (int i = 7; i >= 0; --i)
    {
        counterBytes[i] = counter & 0xFF;
        counter >>= 8;
    }

    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;

    BYTE hash[20];

    BCryptOpenAlgorithmProvider(
        &hAlg, BCRYPT_SHA1_ALGORITHM, nullptr,
        BCRYPT_ALG_HANDLE_HMAC_FLAG);

    BCryptCreateHash(
        hAlg, &hHash, nullptr, 0,
        (PUCHAR)_secret.data(),
        static_cast<ULONG>(_secret.size()), 0);

    BCryptHashData(hHash, counterBytes, 8, 0);
    BCryptFinishHash(hHash, hash, sizeof(hash), 0);

    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    int offset = hash[19] & 0x0F;
    uint32_t binary =
        ((hash[offset] & 0x7F) << 24) |
        ((hash[offset + 1] & 0xFF) << 16) |
        ((hash[offset + 2] & 0xFF) << 8) |
        (hash[offset + 3] & 0xFF);

    return binary % 1000000;
}

bool TOTP::Verify(
    const std::wstring& otp,
    int timestepSeconds,
    int window)
{
    uint64_t unixTime = Utilities::GetUnixTime();
    uint64_t counter = unixTime / timestepSeconds;

    uint32_t input = std::stoul(otp);

    for (int i = -window; i <= window; ++i)
    {
        if (GenerateCode(counter + i) == input)
            return true;
    }

    return false;
}

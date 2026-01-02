#include "Utilities.h"
#include "Windows.h"
#include <vector>
#include <sddl.h>

void Utilities::SplitUsernameAndDomain(const std::wstring& input, std::wstring& outDomain, std::wstring& outUsername)
{
    outDomain.clear();
    outUsername.clear();

    size_t pos = input.find(L'\\');

    if (pos != std::wstring::npos)
    {
        outDomain = input.substr(0, pos);
        outUsername = input.substr(pos + 1);

        if (outDomain == L".")
        {
            // .\User → local machine name
            wchar_t computerName[MAX_COMPUTERNAME_LENGTH + 1];
            DWORD size = MAX_COMPUTERNAME_LENGTH + 1;

            if (GetComputerNameW(computerName, &size))
            {
                outDomain = computerName;
            }
            else
            {
                outDomain.clear(); // fallback
            }
        }
    }
    else
    {
        outUsername = input;
        outDomain.clear();
    }
}

bool Utilities::ResolveUserSid(const std::wstring& inputUsername, std::wstring& outSid)
{
    outSid.clear();

    std::wstring domain;
    std::wstring username;

    // 1. Split username / domain
    SplitUsernameAndDomain(inputUsername, domain, username);

    if (username.empty())
        return false;

    // 2. Query buffer sizes
    DWORD sidSize = 0;
    DWORD domainNameSize = 0;
    SID_NAME_USE sidType = SidTypeUnknown;

    LookupAccountNameW(
        domain.empty() ? nullptr : domain.c_str(),
        username.c_str(),
        nullptr,
        &sidSize,
        nullptr,
        &domainNameSize,
        &sidType
    );

    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER)
        return false;

    // 3. Allocate buffers
    std::vector<BYTE> sidBuffer(sidSize);
    std::vector<wchar_t> domainBuffer(domainNameSize + 1);

    // 4. Lookup actual SID
    if (!LookupAccountNameW(
        domain.empty() ? nullptr : domain.c_str(),
        username.c_str(),
        sidBuffer.data(),
        &sidSize,
        domainBuffer.data(),
        &domainNameSize,
        &sidType))
    {
        return false;
    }

    // 5. Convert SID to string
    LPWSTR stringSid = nullptr;
    if (!ConvertSidToStringSidW(
        reinterpret_cast<PSID>(sidBuffer.data()),
        &stringSid))
    {
        return false;
    }

    outSid.assign(stringSid);
    LocalFree(stringSid);

    return true;
}

uint64_t Utilities::GetUnixTime()
{
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);

    ULARGE_INTEGER ui;
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;

    return (ui.QuadPart - 116444736000000000ULL) / 10000000ULL;
}

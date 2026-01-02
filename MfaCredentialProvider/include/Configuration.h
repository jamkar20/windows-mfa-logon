#pragma once
#include <string>

#include "CCredential.h"
#include "Mode.h"


using namespace std;

class Configuration
{
private:
    wstring language;

public:
    bool clearFields = false;
    bool doAutoLogon = false;
    Mode mode = MODE_GET_CREDENTIAL;

    Configuration()
    {
        language = L"en";
    }

    wstring GetLanguage()
    {
        return language;
    }

    struct PROVIDER
    {
        ICredentialProviderCredentialEvents* pCredentialProviderEvents = nullptr;
        UINT_PTR adviseContext = 0;

        CREDENTIAL_PROVIDER_USAGE_SCENARIO cpu = CPUS_INVALID;
        wchar_t** field_strings = nullptr;
    } provider;

    struct CREDENTIAL
    {
        wstring domain;
        wstring username;
        wstring password;
        wstring otp;


        void Clear()
        {
            username = L"";
            password = L"";
            otp = L"";
            domain = L"";
        }
    } credential;

    bool PasswordMustChange() const
    {
        return mode == MODE_CHANGE_PASSWORD;
    }

    static Mode GetFirstMode()
    {
        return MODE_GET_CREDENTIAL;
    }
};

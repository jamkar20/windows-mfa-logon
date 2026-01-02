//
// THIS CODE AND INFORMATION IS PROVIDED "AS IS" WITHOUT WARRANTY OF
// ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING BUT NOT LIMITED TO
// THE IMPLIED WARRANTIES OF MERCHANTABILITY AND/OR FITNESS FOR A
// PARTICULAR PURPOSE.
//
// Copyright (c) Microsoft Corporation. All rights reserved.
//
//

#ifndef WIN32_NO_STATUS
#include <ntstatus.h>
#define WIN32_NO_STATUS
#endif
#include <unknwn.h>
#include "CCredential.h"

#include "Converter.h"
#include "guid.h"
#include "Logger.h"

CCredential::CCredential(const shared_ptr<Configuration>& c) :
    _config(c),
    _cRef(1),
    _pszUserSid(nullptr),
    _pszQualifiedUserName(nullptr),
    _pCredProvCredentialEvents(nullptr),
    _fChecked(false),
    _dwComboIndex(0),
    _fShowControls(false),
    _fIsLocalUser(false)
{
    LOG_INFO(__FUNCTION__);

    DllAddRef();

    ZeroMemory(_rgCredProvFieldDescriptors, sizeof(_rgCredProvFieldDescriptors));
    ZeroMemory(_rgFieldStatePairs, sizeof(_rgFieldStatePairs));
    ZeroMemory(_rgFieldStrings, sizeof(_rgFieldStrings));
}

CCredential::~CCredential()
{
    LOG_INFO(__FUNCTION__);

    if (_rgFieldStrings[MFI_PASSWORD])
    {
        size_t lenPassword = wcslen(_rgFieldStrings[MFI_PASSWORD]);
        SecureZeroMemory(_rgFieldStrings[MFI_PASSWORD], lenPassword * sizeof(*_rgFieldStrings[MFI_PASSWORD]));
    }
    for (int i = 0; i < ARRAYSIZE(_rgFieldStrings); i++)
    {
        CoTaskMemFree(_rgFieldStrings[i]);
        CoTaskMemFree(_rgCredProvFieldDescriptors[i].pszLabel);
    }
    CoTaskMemFree(_pszUserSid);
    CoTaskMemFree(_pszQualifiedUserName);
    DllRelease();
}


// Initializes one credential with the field information passed in.
// Set the value of the MFI_LARGE_TEXT field to pwzUsername.
HRESULT CCredential::Initialize(CREDENTIAL_PROVIDER_USAGE_SCENARIO cpus,
                                _In_ CREDENTIAL_PROVIDER_FIELD_DESCRIPTOR const* rgcpfd,
                                _In_ FIELD_STATE_PAIR const* rgfsp,
                                _In_ ICredentialProviderUser* pcpUser)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr = S_OK;
    UNREFERENCED_PARAMETER(pcpUser);

    // GUID guidProvider;
    // pcpUser->GetProviderID(&guidProvider);
    // _fIsLocalUser = (guidProvider == Identity_LocalUserProvider);

    // Copy the field descriptors for each field. This is useful if you want to vary the field
    // descriptors based on what Usage scenario the credential was created for.
    for (DWORD i = 0; SUCCEEDED(hr) && i < ARRAYSIZE(_rgCredProvFieldDescriptors); i++)
    {
        _rgFieldStatePairs[i] = rgfsp[i];
        hr = FieldDescriptorCopy(rgcpfd[i], &_rgCredProvFieldDescriptors[i]);
    }

    // Initialize the String value of all the fields.
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"Sample Credential", &_rgFieldStrings[MFI_LABEL]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"Sample Credential Provider", &_rgFieldStrings[MFI_LARGE_TEXT]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"", &_rgFieldStrings[MFI_USERNAME]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"", &_rgFieldStrings[MFI_PASSWORD]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"", &_rgFieldStrings[MFI_OTP]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"", &_rgFieldStrings[MFI_TRY_AGAIN]);
    }
    if (SUCCEEDED(hr))
    {
        hr = SHStrDupW(L"Submit", &_rgFieldStrings[MFI_SUBMIT_BUTTON]);
    }
    // if (SUCCEEDED(hr))
    // {
    //     hr = pcpUser->GetStringValue(PKEY_Identity_QualifiedUserName, &_pszQualifiedUserName);
    // }


    // if (SUCCEEDED(hr))
    // {
    //     hr = pcpUser->GetSid(&_pszUserSid);
    // }

    return hr;
}

HRESULT CCredential::SetMode(Mode mode)
{
    LOG_INFO(__FUNCTION__);

    if (_pCredProvCredentialEvents == nullptr)
    {
        LOG_ERROR("SetMode called without CredentialEvents available!");
        return E_FAIL;
    }
    if (mode != MODE_NO_CHANGE)
    {
        _config->mode = mode;
    }

    HRESULT hr = S_OK;
    const Mode oldMode = _config->mode;

    wstring smallText;

    switch (mode)
    {
    case MODE_GET_CREDENTIAL:
        {
            // Get Username & Password
            LOG_INFO("Processing MODE_GET_CREDENTIAL ...");
            ClearScreen();
            _pCredProvCredentialEvents->SetFieldState(this, MFI_USERNAME, CPFS_DISPLAY_IN_SELECTED_TILE);
            _pCredProvCredentialEvents->SetFieldState(this, MFI_PASSWORD, CPFS_DISPLAY_IN_SELECTED_TILE);
            _pCredProvCredentialEvents->SetFieldState(this, MFI_SUBMIT_BUTTON, CPFS_DISPLAY_IN_SELECTED_TILE);
            _pCredProvCredentialEvents->SetFieldSubmitButton(this, MFI_SUBMIT_BUTTON, MFI_PASSWORD);
            break;
        }
    case MODE_CHANGE_PASSWORD:
        {
            LOG_INFO("Processing MODE_CHANGE_PASSWORD ...");

            // Get New Password & Change Password
            break;
        }
    case MODE_GET_OTP:
        {
            LOG_INFO("Processing MODE_GET_OTP ...");

            // Get OTP
            ClearScreen();
            _pCredProvCredentialEvents->SetFieldState(this,MFI_OTP,CPFS_DISPLAY_IN_SELECTED_TILE);
            _pCredProvCredentialEvents->SetFieldState(this, MFI_SUBMIT_BUTTON, CPFS_DISPLAY_IN_SELECTED_TILE);
            _pCredProvCredentialEvents->SetFieldSubmitButton(this, MFI_SUBMIT_BUTTON, MFI_OTP);
            break;
        }
    case MODE_WRONG_OTP:
        {
            LOG_INFO("Processing MODE_WRONG_OTP ...");
            // Wrong OTP
            break;
        }
    case MODE_WRONG_PASSWORD:
        {
            LOG_INFO("Processing MODE_WRONG_PASSWORD ...");

            // Wrong OTP
            break;
        }
    case MODE_AUTOLOGON:
        {
            LOG_INFO("Processing MODE_AUTOLOGON ...");

            break;
        }

    case MODE_NO_CHANGE:
        break;
    default:
        LOG_ERROR("SetMode: Unknown mode");
        break;
    }

    // Large text is used to display the username that is currently loggin in like username@domain
    // There are also settings to hide this, making it either username or nothing.
    wstring largeText;
    if (!_config->credential.username.empty())
    {
        largeText = _config->credential.username;
    }
    if (!_config->credential.domain.empty() && !largeText.empty())
    {
        largeText.append(L"@").append(_config->credential.domain);
    }


    return hr;
}

HRESULT CCredential::ResetMode() const
{
    _config->mode = Configuration::GetFirstMode();
    return S_OK;
}

HRESULT CCredential::ClearScreen()
{
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_LARGE_TEXT, CPFS_HIDDEN);
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_USERNAME, CPFS_HIDDEN);
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_PASSWORD, CPFS_HIDDEN);
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_OTP, CPFS_HIDDEN);
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_TRY_AGAIN, CPFS_HIDDEN);
    this->_pCredProvCredentialEvents->SetFieldState(this, MFI_SUBMIT_BUTTON, CPFS_HIDDEN);
    return S_OK;
}

HRESULT CCredential::DisplayMessage(const string& message)
{
    return this->DisplayMessage(Converter::StringToWString(message));
}

HRESULT CCredential::DisplayMessage(const wstring& message)
{
    if (this->_pCredProvCredentialEvents != nullptr)
    {
        HRESULT hr = this->_pCredProvCredentialEvents->SetFieldState(this, MFI_LARGE_TEXT,
            CPFS_DISPLAY_IN_SELECTED_TILE);
        if (SUCCEEDED(hr))
            return this->_pCredProvCredentialEvents->SetFieldString(this, MFI_LARGE_TEXT, message.c_str());
    }
    return E_INVALIDARG;
}

// LogonUI calls this in order to give us a callback in case we need to notify it of anything.
HRESULT CCredential::Advise(_In_ ICredentialProviderCredentialEvents* pcpce)
{
    LOG_INFO(__FUNCTION__);

    if (_pCredProvCredentialEvents != nullptr)
    {
        _pCredProvCredentialEvents->Release();
    }

    if (!_config->doAutoLogon)
    {
        SetMode(Configuration::GetFirstMode());
    }

    return pcpce->QueryInterface(IID_PPV_ARGS(&_pCredProvCredentialEvents));
}

// LogonUI calls this to tell us to release the callback.
HRESULT CCredential::UnAdvise()
{
    LOG_INFO(__FUNCTION__);

    if (_pCredProvCredentialEvents)
    {
        _pCredProvCredentialEvents->Release();
    }
    _pCredProvCredentialEvents = nullptr;

    if (!_config->doAutoLogon)
    {
        // FullReset();
    }

    return S_OK;
}

// LogonUI calls this function when our tile is selected (zoomed)
// If you simply want fields to show/hide based on the selected state,
// there's no need to do anything here - you can set that up in the
// field definitions. But if you want to do something
// more complicated, like change the contents of a field when the tile is
// selected, you would do it here.
HRESULT CCredential::SetSelected(_Out_ BOOL* pbAutoLogon)
{
    LOG_INFO(__FUNCTION__);

    *pbAutoLogon = FALSE;

    if (_config->doAutoLogon)
    {
        *pbAutoLogon = TRUE;
        LOG_DEBUG("AutoLogon enabled!");
        _config->doAutoLogon = false;
    }
    else
    {
    }
    return S_OK;
}

// Similarly to SetSelected, LogonUI calls this when your tile was selected
// and now no longer is. The most common thing to do here (which we do below)
// is to clear out the password field.
HRESULT CCredential::SetDeselected()
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr = S_OK;
    if (_rgFieldStrings[MFI_PASSWORD])
    {
        size_t lenPassword = wcslen(_rgFieldStrings[MFI_PASSWORD]);
        SecureZeroMemory(_rgFieldStrings[MFI_PASSWORD], lenPassword * sizeof(*_rgFieldStrings[MFI_PASSWORD]));

        CoTaskMemFree(_rgFieldStrings[MFI_PASSWORD]);
        hr = SHStrDupW(L"", &_rgFieldStrings[MFI_PASSWORD]);

        if (SUCCEEDED(hr) && _pCredProvCredentialEvents)
        {
            _pCredProvCredentialEvents->SetFieldString(this, MFI_PASSWORD, _rgFieldStrings[MFI_PASSWORD]);
        }
    }

    return hr;
}

// Get info for a particular field of a tile. Called by logonUI to get information
// to display the tile.
HRESULT CCredential::GetFieldState(DWORD dwFieldID,
                                   _Out_ CREDENTIAL_PROVIDER_FIELD_STATE* pcpfs,
                                   _Out_ CREDENTIAL_PROVIDER_FIELD_INTERACTIVE_STATE* pcpfis)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr;

    // Validate our parameters.
    if ((dwFieldID < ARRAYSIZE(_rgFieldStatePairs)))
    {
        *pcpfs = _rgFieldStatePairs[dwFieldID].cpfs;
        *pcpfis = _rgFieldStatePairs[dwFieldID].cpfis;
        hr = S_OK;
    }
    else
    {
        hr = E_INVALIDARG;
    }
    return hr;
}

// Sets ppwsz to the string value of the field at the index dwFieldID
HRESULT CCredential::GetStringValue(DWORD dwFieldID, _Outptr_result_nullonfailure_ PWSTR* ppwsz)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr;
    *ppwsz = nullptr;

    // Check to make sure dwFieldID is a legitimate index
    if (dwFieldID < ARRAYSIZE(_rgCredProvFieldDescriptors))
    {
        // Make a copy of the string and return that. The caller
        // is responsible for freeing it.
        hr = SHStrDupW(_rgFieldStrings[dwFieldID], ppwsz);
    }
    else
    {
        hr = E_INVALIDARG;
    }

    return hr;
}

// Get the image to show in the user tile
HRESULT CCredential::GetBitmapValue(DWORD dwFieldID, _Outptr_result_nullonfailure_ HBITMAP* phbmp)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr;
    *phbmp = nullptr;

    if ((MFI_TILEIMAGE == dwFieldID))
    {
        HBITMAP hbmp = LoadBitmap(HINST_THISDLL, MAKEINTRESOURCE(IDB_TILE_IMAGE));
        if (hbmp != nullptr)
        {
            hr = S_OK;
            *phbmp = hbmp;
        }
        else
        {
            hr = HRESULT_FROM_WIN32(GetLastError());
        }
    }
    else
    {
        hr = E_INVALIDARG;
    }

    return hr;
}

// Sets pdwAdjacentTo to the index of the field the submit button should be
// adjacent to. We recommend that the submit button is placed next to the last
// field which the user is required to enter information in. Optional fields
// should be below the submit button.
HRESULT CCredential::GetSubmitButtonValue(DWORD dwFieldID, _Out_ DWORD* pdwAdjacentTo)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr;

    if (MFI_SUBMIT_BUTTON == dwFieldID)
    {
        // pdwAdjacentTo is a pointer to the fieldID you want the submit button to
        // appear next to.
        *pdwAdjacentTo = MFI_PASSWORD;
        hr = S_OK;
    }
    else
    {
        hr = E_INVALIDARG;
    }
    return hr;
}

// Sets the value of a field which can accept a string as a value.
// This is called on each keystroke when a user types into an edit field
HRESULT CCredential::SetStringValue(DWORD dwFieldID, _In_ PCWSTR pwz)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr;

    // Validate parameters.
    if (dwFieldID < ARRAYSIZE(_rgCredProvFieldDescriptors) &&
        (CPFT_EDIT_TEXT == _rgCredProvFieldDescriptors[dwFieldID].cpft ||
            CPFT_PASSWORD_TEXT == _rgCredProvFieldDescriptors[dwFieldID].cpft))
    {
        PWSTR* ppwszStored = &_rgFieldStrings[dwFieldID];
        CoTaskMemFree(*ppwszStored);
        hr = SHStrDupW(pwz, ppwszStored);
    }
    else
    {
        hr = E_INVALIDARG;
    }

    return hr;
}

// Returns whether a checkbox is checked or not as well as its label.
HRESULT CCredential::GetCheckboxValue(DWORD dwFieldID, _Out_ BOOL* pbChecked,
                                      _Outptr_result_nullonfailure_ PWSTR* ppwszLabel)
{
    LOG_INFO(__FUNCTION__);

    return E_NOTIMPL;
}

// Sets whether the specified checkbox is checked or not.
HRESULT CCredential::SetCheckboxValue(DWORD dwFieldID, BOOL bChecked)
{
    LOG_INFO(__FUNCTION__);

    return E_NOTIMPL;
}

// Returns the number of items to be included in the combobox (pcItems), as well as the
// currently selected item (pdwSelectedItem).
HRESULT CCredential::GetComboBoxValueCount(DWORD dwFieldID, _Out_ DWORD* pcItems,
                                           _Deref_out_range_(<, *pcItems) _Out_ DWORD* pdwSelectedItem)
{
    LOG_INFO(__FUNCTION__);

    return E_NOTIMPL;
}

// Called iteratively to fill the combobox with the string (ppwszItem) at index dwItem.
HRESULT CCredential::GetComboBoxValueAt(DWORD dwFieldID, DWORD dwItem, _Outptr_result_nullonfailure_ PWSTR* ppwszItem)
{
    LOG_INFO(__FUNCTION__);

    return E_NOTIMPL;
}

// Called when the user changes the selected item in the combobox.
HRESULT CCredential::SetComboBoxSelectedValue(DWORD dwFieldID, DWORD dwSelectedItem)
{
    LOG_INFO(__FUNCTION__);

    return E_NOTIMPL;
}

// Called when the user clicks a command link.
HRESULT CCredential::CommandLinkClicked(DWORD dwFieldID)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr = S_OK;

    CREDENTIAL_PROVIDER_FIELD_STATE cpfsShow = CPFS_HIDDEN;

    // Validate parameter.
    if (dwFieldID < ARRAYSIZE(_rgCredProvFieldDescriptors) &&
        (CPFT_COMMAND_LINK == _rgCredProvFieldDescriptors[dwFieldID].cpft))
    {
        HWND hwndOwner = nullptr;
        switch (dwFieldID)
        {
        case MFI_TRY_AGAIN:
            if (_pCredProvCredentialEvents)
            {
                _pCredProvCredentialEvents->OnCreatingWindow(&hwndOwner);
            }

            // Pop a messagebox indicating the click.
            ::MessageBox(hwndOwner, L"Command link clicked", L"Click!", 0);
            break;
        default:
            hr = E_INVALIDARG;
        }
    }
    else
    {
        hr = E_INVALIDARG;
    }

    return hr;
}

// Collect the username and password into a serialized credential for the correct usage scenario
// (logon/unlock is what's demonstrated in this sample).  LogonUI then passes these credentials
// back to the system to log on.
HRESULT CCredential::GetSerialization(_Out_ CREDENTIAL_PROVIDER_GET_SERIALIZATION_RESPONSE* pcpgsr,
                                      _Out_ CREDENTIAL_PROVIDER_CREDENTIAL_SERIALIZATION* pcpcs,
                                      _Outptr_result_maybenull_ PWSTR* ppwszOptionalStatusText,
                                      _Out_ CREDENTIAL_PROVIDER_STATUS_ICON* pcpsiOptionalStatusIcon)
{
    LOG_INFO(__FUNCTION__);

    HRESULT hr = E_UNEXPECTED;
    *pcpgsr = CPGSR_NO_CREDENTIAL_NOT_FINISHED;
    *ppwszOptionalStatusText = nullptr;
    *pcpsiOptionalStatusIcon = CPSI_NONE;
    ZeroMemory(pcpcs, sizeof(*pcpcs));

    // For local user, the domain and user name can be split from _pszQualifiedUserName (domain\username).
    // CredPackAuthenticationBuffer() cannot be used because it won't work with unlock scenario.
    if (_fIsLocalUser)
    {
        PWSTR pwzProtectedPassword;
        hr = ProtectIfNecessaryAndCopyPassword(_rgFieldStrings[MFI_PASSWORD], _config->provider.cpu,
                                               &pwzProtectedPassword);
        if (SUCCEEDED(hr))
        {
            PWSTR pszDomain;
            PWSTR pszUsername;
            hr = SplitDomainAndUsername(_pszQualifiedUserName, &pszDomain, &pszUsername);
            if (SUCCEEDED(hr))
            {
                KERB_INTERACTIVE_UNLOCK_LOGON kiul;
                hr = KerbInteractiveUnlockLogonInit(pszDomain, pszUsername, pwzProtectedPassword, _config->provider.cpu,
                                                    &kiul);
                if (SUCCEEDED(hr))
                {
                    // We use KERB_INTERACTIVE_UNLOCK_LOGON in both unlock and logon scenarios.  It contains a
                    // KERB_INTERACTIVE_LOGON to hold the creds plus a LUID that is filled in for us by Winlogon
                    // as necessary.
                    hr = KerbInteractiveUnlockLogonPack(kiul, &pcpcs->rgbSerialization, &pcpcs->cbSerialization);
                    if (SUCCEEDED(hr))
                    {
                        ULONG ulAuthPackage;
                        hr = RetrieveNegotiateAuthPackage(&ulAuthPackage);
                        if (SUCCEEDED(hr))
                        {
                            pcpcs->ulAuthenticationPackage = ulAuthPackage;
                            pcpcs->clsidCredentialProvider = CLSID_CMFA;
                            // At this point the credential has created the serialized credential used for logon
                            // By setting this to CPGSR_RETURN_CREDENTIAL_FINISHED we are letting logonUI know
                            // that we have all the information we need and it should attempt to submit the
                            // serialized credential.
                            *pcpgsr = CPGSR_RETURN_CREDENTIAL_FINISHED;
                        }
                    }
                }
                CoTaskMemFree(pszDomain);
                CoTaskMemFree(pszUsername);
            }
            CoTaskMemFree(pwzProtectedPassword);
        }
    }
    else
    {
        DWORD dwAuthFlags = CRED_PACK_PROTECTED_CREDENTIALS | CRED_PACK_ID_PROVIDER_CREDENTIALS;

        // First get the size of the authentication buffer to allocate
        if (!CredPackAuthenticationBuffer(dwAuthFlags, _pszQualifiedUserName,
                                          const_cast<PWSTR>(_rgFieldStrings[MFI_PASSWORD]), nullptr,
                                          &pcpcs->cbSerialization) &&
            (GetLastError() == ERROR_INSUFFICIENT_BUFFER))
        {
            pcpcs->rgbSerialization = static_cast<byte*>(CoTaskMemAlloc(pcpcs->cbSerialization));
            if (pcpcs->rgbSerialization != nullptr)
            {
                hr = S_OK;

                // Retrieve the authentication buffer
                if (CredPackAuthenticationBuffer(dwAuthFlags, _pszQualifiedUserName,
                                                 const_cast<PWSTR>(_rgFieldStrings[MFI_PASSWORD]),
                                                 pcpcs->rgbSerialization, &pcpcs->cbSerialization))
                {
                    ULONG ulAuthPackage;
                    hr = RetrieveNegotiateAuthPackage(&ulAuthPackage);
                    if (SUCCEEDED(hr))
                    {
                        pcpcs->ulAuthenticationPackage = ulAuthPackage;
                        pcpcs->clsidCredentialProvider = CLSID_CMFA;

                        // At this point the credential has created the serialized credential used for logon
                        // By setting this to CPGSR_RETURN_CREDENTIAL_FINISHED we are letting logonUI know
                        // that we have all the information we need and it should attempt to submit the
                        // serialized credential.
                        *pcpgsr = CPGSR_RETURN_CREDENTIAL_FINISHED;
                    }
                }
                else
                {
                    hr = HRESULT_FROM_WIN32(GetLastError());
                    if (SUCCEEDED(hr))
                    {
                        hr = E_FAIL;
                    }
                }

                if (FAILED(hr))
                {
                    CoTaskMemFree(pcpcs->rgbSerialization);
                }
            }
            else
            {
                hr = E_OUTOFMEMORY;
            }
        }
    }
    return hr;
}

struct REPORT_RESULT_STATUS_INFO
{
    NTSTATUS ntsStatus;
    NTSTATUS ntsSubstatus;
    PWSTR pwzMessage;
    CREDENTIAL_PROVIDER_STATUS_ICON cpsi;
};

static const REPORT_RESULT_STATUS_INFO s_rgLogonStatusInfo[] =
{
    {STATUS_LOGON_FAILURE, STATUS_SUCCESS, L"Incorrect password or username.", CPSI_ERROR,},
    {STATUS_ACCOUNT_RESTRICTION, STATUS_ACCOUNT_DISABLED, L"The account is disabled.", CPSI_WARNING},
};

// ReportResult is completely optional.  Its purpose is to allow a credential to customize the string
// and the icon displayed in the case of a logon failure.  For example, we have chosen to
// customize the error shown in the case of bad username/password and in the case of the account
// being disabled.
HRESULT CCredential::ReportResult(NTSTATUS ntsStatus,
                                  NTSTATUS ntsSubstatus,
                                  _Outptr_result_maybenull_ PWSTR* ppwszOptionalStatusText,
                                  _Out_ CREDENTIAL_PROVIDER_STATUS_ICON* pcpsiOptionalStatusIcon)
{
    LOG_INFO(__FUNCTION__);

    *ppwszOptionalStatusText = nullptr;
    *pcpsiOptionalStatusIcon = CPSI_NONE;

    DWORD dwStatusInfo = static_cast<DWORD>(-1);

    // Look for a match on status and substatus.
    for (DWORD i = 0; i < ARRAYSIZE(s_rgLogonStatusInfo); i++)
    {
        if (s_rgLogonStatusInfo[i].ntsStatus == ntsStatus && s_rgLogonStatusInfo[i].ntsSubstatus == ntsSubstatus)
        {
            dwStatusInfo = i;
            break;
        }
    }

    if (static_cast<DWORD>(-1) != dwStatusInfo)
    {
        if (SUCCEEDED(SHStrDupW(s_rgLogonStatusInfo[dwStatusInfo].pwzMessage, ppwszOptionalStatusText)))
        {
            *pcpsiOptionalStatusIcon = s_rgLogonStatusInfo[dwStatusInfo].cpsi;
        }
    }

    // If we failed the logon, try to erase the password field.
    if (FAILED(HRESULT_FROM_NT(ntsStatus)))
    {
        if (_pCredProvCredentialEvents)
        {
            _pCredProvCredentialEvents->SetFieldString(this, MFI_PASSWORD, L"");
        }
    }

    // Since nullptr is a valid value for *ppwszOptionalStatusText and *pcpsiOptionalStatusIcon
    // this function can't fail.
    return S_OK;
}

// Gets the SID of the user corresponding to the credential.
HRESULT CCredential::GetUserSid(_Outptr_result_nullonfailure_ PWSTR* ppszSid)
{
    LOG_INFO(__FUNCTION__);

    *ppszSid = nullptr;
    HRESULT hr = E_UNEXPECTED;
    if (_pszUserSid != nullptr)
    {
        hr = SHStrDupW(_pszUserSid, ppszSid);
    }
    // Return S_FALSE with a null SID in ppszSid for the
    // credential to be associated with an empty user tile.
    return hr;
}

// GetFieldOptions to enable the password reveal button and touch keyboard auto-invoke in the password field.
HRESULT CCredential::GetFieldOptions(DWORD dwFieldID,
                                     _Out_ CREDENTIAL_PROVIDER_CREDENTIAL_FIELD_OPTIONS* pcpcfo)
{
    LOG_INFO(__FUNCTION__);

    *pcpcfo = CPCFO_NONE;

    if (dwFieldID == MFI_PASSWORD)
    {
        *pcpcfo = CPCFO_ENABLE_PASSWORD_REVEAL;
    }
    else if (dwFieldID == MFI_TILEIMAGE)
    {
        *pcpcfo = CPCFO_ENABLE_TOUCH_KEYBOARD_AUTO_INVOKE;
    }

    return S_OK;
}

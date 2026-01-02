#pragma once
#include <string>
#include <Windows.h>

using namespace std;
class Converter
{
public:
    
    static string WStringToString(const std::wstring& wstr)
    {
        char* szTo = new char[wstr.length() + 1];
        szTo[wstr.size()] = '\0';
        WideCharToMultiByte(CP_ACP, 0, wstr.c_str(), -1, szTo, static_cast<int>(wstr.length()), nullptr, nullptr);
        std::string strTo = szTo;
        delete[] szTo;
        return strTo;

    }
    
    static wstring StringToWString(const string& str)
    {
        return wstring(str.begin(), str.end());
    }
    
    static wchar_t* StringToWchar(const std::string& str) {
        int wchars_num = MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, nullptr, 0);
        wchar_t* wstr = new wchar_t[wchars_num];
        MultiByteToWideChar(CP_UTF8, 0, str.c_str(), -1, wstr, wchars_num);
        return wstr;
    }
    
};

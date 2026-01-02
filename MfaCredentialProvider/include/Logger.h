#pragma once
#include <string>
#include <windows.h>

enum class LogLevel : int
{
    None = 0,
    Error = 1,
    Warn = 2,
    Info = 3,
    Debug = 4
};

inline std::wstring ToWString(const char* s)
{
    if (!s) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s, -1, nullptr, 0);
    std::wstring ws(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s, -1, &ws[0], len);
    return ws;
}


void Logger_Initialize();
void Logger_Shutdown();

void Logger_Log(
    LogLevel level,
    const wchar_t* file,
    int line,
    const std::wstring& message
);
void Logger_Log(
    LogLevel level,
    const wchar_t* file,
    int line,
    const char* message
);

inline const wchar_t* ShortFileName(const wchar_t* path)
{
    if (!path) return L"";
    const wchar_t* last = wcsrchr(path, L'\\');
    return last ? last + 1 : path;
}

#define LOG_ERROR(msg) Logger_Log(LogLevel::Error, ShortFileName(__FILEW__), __LINE__, msg)
#define LOG_WARN(msg)  Logger_Log(LogLevel::Warn,  ShortFileName(__FILEW__), __LINE__, msg)
#define LOG_INFO(msg)  Logger_Log(LogLevel::Info,  ShortFileName(__FILEW__), __LINE__, msg)
#define LOG_DEBUG(msg) Logger_Log(LogLevel::Debug, ShortFileName(__FILEW__), __LINE__, msg)

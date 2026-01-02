#include "Logger.h"
#include <windows.h>
#include <fstream>
#include <mutex>
#include <sstream>
#include <ctime>

static bool g_Initialized = false;
static std::mutex g_LogMutex;


static std::wstring GetLogPath()
{
    CreateDirectoryW(L"C:\\ProgramData\\Mfa", nullptr);
    CreateDirectoryW(L"C:\\ProgramData\\Mfa\\Logs", nullptr);
    return L"C:\\ProgramData\\Mfa\\Logs\\credential-provider.log";
}

void Logger_Initialize()
{
    if (g_Initialized) return;
    g_Initialized = true;
}

void Logger_Shutdown()
{
    g_Initialized = false;
}

static std::wstring Timestamp()
{
    SYSTEMTIME st;
    GetLocalTime(&st);

    wchar_t buf[64];
    swprintf_s(buf, L"%04d-%02d-%02d %02d:%02d:%02d.%03d",
               st.wYear, st.wMonth, st.wDay,
               st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    return buf;
}

void Logger_Log(LogLevel level, const wchar_t* file, int line, const std::wstring& msg)
{
    if (!g_Initialized || level == LogLevel::None)
        return;
    
    if (!g_LogMutex.try_lock())
        return;

    std::wstringstream ss;
    ss << Timestamp()
        << L" [" << GetCurrentProcessId() << L":" << GetCurrentThreadId() << L"] ";

    switch (level)
    {
    case LogLevel::Error: ss << L"[ERROR] ";
        break;
    case LogLevel::Warn: ss << L"[WARN ] ";
        break;
    case LogLevel::Info: ss << L"[INFO ] ";
        break;
    case LogLevel::Debug: ss << L"[DEBUG] ";
        break;
    default: break;
    }

    ss << file << L":" << line << L" - " << msg << L"\n";

    std::wstring final = ss.str();

    std::lock_guard<std::mutex> lock(g_LogMutex);
    std::wofstream fileStream(GetLogPath(), std::ios::app);
    if (fileStream.is_open())
        fileStream << final;
}

void Logger_Log(LogLevel level, const wchar_t* file, int line, const char* msg)
{
    Logger_Log(level, file, line, ToWString(msg));
}

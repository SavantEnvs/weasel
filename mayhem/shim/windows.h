#pragma once
// minimal Win32 shim for building WeaselIPC's response parser on Linux
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <vector>
#include <string>
typedef wchar_t WCHAR, TCHAR; typedef WCHAR* LPWSTR; typedef const WCHAR* LPCWSTR;
typedef char* LPSTR; typedef const char* LPCSTR;
typedef unsigned int UINT, UINT32; typedef uint32_t DWORD; typedef int BOOL; typedef int32_t LONG, HRESULT, LSTATUS;
typedef unsigned short LANGID, WORD; typedef unsigned char BYTE, *LPBYTE; typedef void* HKEY; typedef void* HWND; typedef void* HANDLE;
typedef intptr_t LPARAM; typedef uintptr_t WPARAM;
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define CP_UTF8 65001
#define CP_ACP 0
#define _countof(a) (sizeof(a)/sizeof((a)[0]))
#define HKEY_CURRENT_USER ((HKEY)1)
#define HKEY_LOCAL_MACHINE ((HKEY)2)
#define RRF_RT_REG_DWORD 0x10
#define RRF_RT_REG_SZ 2
#define REG_DWORD 4
#define ERROR_SUCCESS 0
#define ERROR_CALL_NOT_IMPLEMENTED 120
#define S_OK 0
#define SUCCEEDED(hr) ((hr) >= 0)
#define FORMAT_MESSAGE_FROM_SYSTEM 0x1000
#define FORMAT_MESSAGE_IGNORE_INSERTS 0x200
#define MB_OK 0
#define MB_ICONERROR 0x10
#define MAKELANGID(p, s) ((((WORD)(s)) << 10) | (WORD)(p))
#define LANG_CHINESE 0x04
#define LANG_ENGLISH 0x09
#define SUBLANG_CHINESE_TRADITIONAL 1
#define SUBLANG_CHINESE_SIMPLIFIED 2
#define SUBLANG_CHINESE_HONGKONG 3
#define SUBLANG_CHINESE_SINGAPORE 4
#define SUBLANG_CHINESE_MACAU 5
#define SUBLANG_ENGLISH_US 1
int MultiByteToWideChar(UINT, DWORD, const char*, int, WCHAR*, int);
int WideCharToMultiByte(UINT, DWORD, const WCHAR*, int, char*, int, const char*, BOOL*);
BOOL GetUserName(WCHAR*, DWORD*);
DWORD ExpandEnvironmentStringsW(LPCWSTR, LPWSTR, DWORD);
LSTATUS RegGetValue(HKEY, LPCWSTR, LPCWSTR, DWORD, DWORD*, void*, DWORD*);
UINT GetSystemWow64DirectoryW(LPWSTR, UINT);
DWORD GetLastError();
[[noreturn]] void ExitProcess(UINT);
LANGID GetUserDefaultUILanguage();
void OutputDebugString(LPCWSTR);
DWORD FormatMessageA(DWORD, const void*, DWORD, DWORD, char*, DWORD, void*);
int MessageBoxA(HWND, const char*, const char*, UINT);
inline int localtime_s(std::tm* t, const time_t* tt) { return localtime_r(tt, t) ? 0 : 1; }
inline int _wtoi(const wchar_t* s) { return (int)wcstol(s, nullptr, 10); }
#define WM_APP 0x8000
struct RECT { LONG left, top, right, bottom; };

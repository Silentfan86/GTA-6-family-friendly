// Nur fuer den Test unter Linux: das Noetigste von windows.h
#pragma once
#include <cstdint>
#include <cwchar>
#define __declspec(x)
#define WINAPI
#define APIENTRY
#define MAX_PATH 260
#define VK_NEXT 0x22
#define VK_PRIOR 0x21
#define DLL_PROCESS_ATTACH 1
#define DLL_PROCESS_DETACH 0
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x800
typedef void *HMODULE, *LPVOID; typedef uint32_t DWORD, UINT; typedef uint16_t WORD; typedef uint8_t BYTE; typedef uint64_t ULONGLONG;
typedef uintptr_t UINT_PTR; typedef size_t SIZE_T; typedef int16_t SHORT;
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
extern "C" { HMODULE GetModuleHandleW(const wchar_t*); DWORD GetFileAttributesW(const wchar_t*); DWORD GetPrivateProfileSectionW(const wchar_t*, wchar_t*, DWORD, const wchar_t*); uint64_t GetTickCount64(); DWORD GetModuleFileNameW(HMODULE, wchar_t*, DWORD); UINT GetPrivateProfileIntW(const wchar_t*, const wchar_t*, int, const wchar_t*);
DWORD GetPrivateProfileStringW(const wchar_t*, const wchar_t*, const wchar_t*, wchar_t*, DWORD, const wchar_t*); int WritePrivateProfileStringW(const wchar_t*, const wchar_t*, const wchar_t*, const wchar_t*); HMODULE LoadLibraryExW(const wchar_t*, void*, DWORD); void* GetProcAddress(HMODULE, const char*); }
#define VK_RETURN 0x0D
#define VK_MENU 0x12
#define INPUT_KEYBOARD 1
#define KEYEVENTF_KEYUP 2
typedef void *HANDLE, *HWND;
struct KEYBDINPUT { WORD wVk, wScan; DWORD dwFlags, time; uintptr_t dwExtraInfo; };
struct INPUT { DWORD type; KEYBDINPUT ki; };
extern "C" { UINT SendInput(UINT, INPUT*, int); HWND GetForegroundWindow(); DWORD GetWindowThreadProcessId(HWND, DWORD*); DWORD GetCurrentProcessId(); SHORT GetAsyncKeyState(int);
void Sleep(DWORD); HANDLE CreateThread(void*, size_t, DWORD (*)(void*), void*, DWORD, DWORD*); int CloseHandle(HANDLE); int GetModuleHandleExW(DWORD, const wchar_t*, HMODULE*); [[noreturn]] void FreeLibraryAndExitThread(HMODULE, DWORD); }
#define GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS 4
union LARGE_INTEGER { int64_t QuadPart; };
extern "C" { int QueryPerformanceCounter(LARGE_INTEGER*); int QueryPerformanceFrequency(LARGE_INTEGER*); }

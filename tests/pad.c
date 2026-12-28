// A pretend pad for host_test.
#include <windows.h>
__declspec(dllexport) volatile WORD pad_buttons = 0;
__declspec(dllexport) DWORD WINAPI XInputGetState(DWORD i, void* s) { if (i) return ERROR_DEVICE_NOT_CONNECTED; ZeroMemory(s, 16); ((WORD*)s)[2] = pad_buttons; return 0; }

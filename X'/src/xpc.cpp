#include "xpc.h"
#ifdef _WIN32
#include <windows.h>

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        // Optional: Disables DLL_THREAD_ATTACH/DETACH calls to improve performance
        DisableThreadLibraryCalls(hModule);

        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
    return TRUE;
}
#endif
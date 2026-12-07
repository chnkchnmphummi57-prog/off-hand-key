#include "app.h"

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(module);
        HANDLE thread = CreateThread(nullptr, 0, AppThread, module, 0, nullptr);
        if (thread) CloseHandle(thread);
    }
    return TRUE;
}

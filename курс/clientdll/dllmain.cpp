// dllmain.cpp : Определяет точку входа для приложения DLL.
#include "pch.h"
#include <iostream>
#include <Windows.h>
#include <conio.h>
#include <stdio.h>

BOOL LOCAL_MODE = FALSE;

#if defined(LOCAL_MODE)
#define MNAME TEXT("\\\\*\\mailslot\\Server")
#else
#define MNAME TEXT("\\\\.\\mailslot\\Server")
#endif


BOOL APIENTRY DllMain( HMODULE hModule,DWORD  ul_reason_for_call,LPVOID lpReserved){
    switch (ul_reason_for_call){
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }return TRUE;
}

BOOL bWorking = TRUE;
wchar_t namePC[15];
wchar_t pr_namePC[50];
wchar_t nameCl[15];
HANDLE MailSlotHandle;
HANDLE MailSlot_chek;
HANDLE MailFileHandle;
DWORD CurrentMessageLenght;
DWORD CurrentMessageLenght_c;

extern "C" __declspec(dllimport) BOOL creating_mailslot(wchar_t* name);
extern "C" __declspec(dllimport) BOOL sending_message(wchar_t* message, wchar_t* address);
extern "C" __declspec(dllimport) BOOL Receiving_message(wchar_t* message);

extern "C" __declspec(dllimport) BOOL sending_message_server();
extern "C" __declspec(dllimport) BOOL Receiving_Chek();

extern "C" __declspec(dllimport) void close_handle();
BOOL Receiving_message(wchar_t* message) {
    wchar_t soo[190];
    ZeroMemory(soo, 190);
    GetMailslotInfo((HANDLE)MailSlotHandle, NULL, &CurrentMessageLenght, NULL, NULL);
    if (CurrentMessageLenght != MAILSLOT_NO_MESSAGE) {
        ReadFile((HANDLE)MailSlotHandle, soo, min(CurrentMessageLenght, 380), NULL, NULL);
        swprintf(message, sizeof(soo) / 2, soo);
        return true;
    }
    return false;
}

BOOL creating_mailslot(wchar_t* name) {
    DWORD size = 20;
    wcscpy(nameCl, name);
    GetComputerName(namePC, &size);
    wcscpy(name, namePC);
    wcscpy(pr_namePC, L"\\\\.\\mailslot\\");
    wcscat(pr_namePC, nameCl);
    MailSlotHandle = CreateMailslot(pr_namePC, 0, 1000, 0); if (INVALID_HANDLE_VALUE == MailSlotHandle) return false;
    wcscat(pr_namePC, L"chek");
    MailSlot_chek = CreateMailslot(pr_namePC, 0, 1000, 0); if (INVALID_HANDLE_VALUE == MailSlotHandle) return false;
    return true;
}

BOOL sending_message(wchar_t* message, wchar_t* address) {
    wchar_t soo[191];
    int t = wcslen(message);
    while (1) {
        ZeroMemory(soo, 190);
        swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), L"/soob ");
        swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), address);
        swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), L"(");
        swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), nameCl);
        swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), L")> ");
        swprintf(soo + wcslen(soo), min(151, wcslen(message) + 1), message);
        wcscpy(message, message + 150);
        t -= 150;
        if (!WriteFile(MailFileHandle, soo, 191 * sizeof(wchar_t), NULL, NULL)) return false;
        if (t <= 0) return true;
    }

}

BOOL sending_message_server(){
    wcscpy(pr_namePC, L"/namePC ");
    wcscat(pr_namePC, namePC);
    wcscat(pr_namePC, L" ");
    wcscat(pr_namePC, nameCl);
    MailFileHandle = CreateFile(MNAME, GENERIC_ALL, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (MailFileHandle == INVALID_HANDLE_VALUE) return false;
    if (!WriteFile(MailFileHandle, pr_namePC, sizeof(pr_namePC), NULL, NULL)) return false;
    return true;
}

BOOL Receiving_Chek() {
    wchar_t soo[10];
    ZeroMemory(soo, 10);
    GetMailslotInfo((HANDLE)MailSlot_chek, NULL, &CurrentMessageLenght_c, NULL, NULL);
    if (CurrentMessageLenght_c != MAILSLOT_NO_MESSAGE) {
        ReadFile((HANDLE)MailSlot_chek, soo, CurrentMessageLenght_c, NULL, NULL);
        if (wcscmp(soo, L"serv") == 0) return true;
    }
    return false;
}

void close_handle() {
    wchar_t soo[30];
    ZeroMemory(soo, 30);
    swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), L"/close ");
    swprintf(soo + wcslen(soo), sizeof(soo) / 2 - wcslen(soo), nameCl);
    WriteFile(MailFileHandle, soo, sizeof(soo), NULL, NULL);
    CloseHandle(MailFileHandle);
}

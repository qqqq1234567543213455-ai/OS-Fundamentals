#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <Windows.h>
#include <conio.h>
#include <stdio.h>

BOOL bWorking = TRUE;
#define MNAME TEXT("\\\\.\\mailslot\\Server")//*

DWORD WINAPI send_thread(LPVOID lpParam)
{
    wchar_t  CurrenMessage[200];
    while (bWorking) {
        ZeroMemory(CurrenMessage, sizeof(CurrenMessage));
        memcpy(CurrenMessage, L"Hello!\n", sizeof(L"Hello!\n"));
        if (!WriteFile((HANDLE)lpParam, CurrenMessage, sizeof(L"Hello!\n"), NULL, NULL)) printf("\nError!");
        Sleep(1000);
    }
    return 0;
}

DWORD WINAPI receiving_thread(LPVOID lpParam)
{
    DWORD CurrentMessageLenght;
    wchar_t  CurrenMessage[200];
    HANDLE CurrentMailslotHandle = (HANDLE)lpParam;
    while (bWorking) {
        GetMailslotInfo(CurrentMailslotHandle, NULL, &CurrentMessageLenght, NULL, NULL);
        if (CurrentMessageLenght != MAILSLOT_NO_MESSAGE) {
            ReadFile(CurrentMailslotHandle, CurrenMessage, CurrentMessageLenght, NULL, NULL);
            if (wcsncmp(CurrenMessage, L"new user in database ", 21) == 0) {
                printf("найден новый клиент %ws\n", CurrenMessage + 7);
                
            }
            else {
                if (wcscmp(CurrenMessage, L"|close|") == 0)
                    system("cls");
                else
                    printf("%ws", CurrenMessage);
            }
            ZeroMemory(CurrenMessage, sizeof(CurrenMessage));
        }
        Sleep(20);
    }
    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");

    //берем имя пк
    wchar_t namePC[20];
    DWORD size = 20;
    GetComputerName(namePC, &size);

    wchar_t nameCl[20];
    wcscpy(nameCl, L"qwe1");
    printf("%ws %ws\n", namePC, nameCl);

    //подключение к MailSlot на сервере
    HANDLE MailFile = CreateFile(MNAME, GENERIC_ALL, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (MailFile == INVALID_HANDLE_VALUE) {
        printf("Ждём включение сервера...\n");
        while (TRUE) {
            MailFile = CreateFile(MNAME, GENERIC_ALL, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
            if (MailFile != INVALID_HANDLE_VALUE) break;
        }
    }
    //создали свой MailSlot
    wchar_t pr_namePC[50];

    wcscpy(pr_namePC, L"\\\\.\\mailslot\\");
    wcscat(pr_namePC, nameCl);
    HANDLE MailSlotHandle = CreateMailslot(pr_namePC, 0, 1000, 0);
    if (INVALID_HANDLE_VALUE == MailSlotHandle) { printf("Error!\n"); return 1; }
    printf("создали свой MailSlot\n");

    //отправляем имя нашего ПК на сервер

    wcscpy(pr_namePC, L"namePC ");
    wcscat(pr_namePC, namePC);
    wcscat(pr_namePC, L" ");
    wcscat(pr_namePC, nameCl);
    if (!WriteFile(MailFile, pr_namePC, sizeof(pr_namePC), NULL, NULL)) printf("Error!\n");
    printf("отправили запрос подключения\n");

    //ждем одобрения подключения на сервер
    while (TRUE) {
        DWORD CurrentMessage;
        wchar_t  confirmation[400];
        GetMailslotInfo(MailSlotHandle, NULL, &CurrentMessage, NULL, NULL);
        if (CurrentMessage != MAILSLOT_NO_MESSAGE) {
            ReadFile(MailSlotHandle, confirmation, CurrentMessage, NULL, NULL);
            if (wcsncmp(confirmation, L"к серверу подключено", 20) == 0) {
                printf("%ws\n", confirmation);
                break;
            }
        }
        Sleep(20);
    }

    //запустили нити
    HANDLE ReceivingThread = CreateThread(NULL, 0, receiving_thread, MailSlotHandle, NULL, NULL);
    HANDLE SendThread = CreateThread(NULL, 0, send_thread, MailFile, NULL, NULL);

    printf("Для выхода нажмите ESC\n");
    while (TRUE) {
        if (_getch() == 27) {
            bWorking = FALSE;
            break;
        }
    }

    CloseHandle(MailFile);
    CloseHandle(SendThread);
    CloseHandle(ReceivingThread);
    return 0;
}


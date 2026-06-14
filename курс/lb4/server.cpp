#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <Windows.h>
#include <conio.h>

BOOL LOCAL_MODE = FALSE;
#define MNAME TEXT("\\\\.\\mailslot\\Server")

BOOL bWorking = TRUE;
BOOL del = TRUE;
struct client_base {
    wchar_t client_name[15];    //имя клиента
    HANDLE MailFileChek;        //дескриптор mailslot клиента для поддержания в сети
    HANDLE client_File;         //дескриптор mailslot клиента для отправки сообщений
    struct client_base* next;   //следующий
};
struct client_base* head, * last;

//добавление новых клиентов в базу данных
void add_client(wchar_t client_name[400]) {
    struct client_base* p;

    if ((p = (client_base*)malloc(sizeof(struct client_base))) == NULL) { printf("Ошибка при распределении памяти!\n"); return; }
    wchar_t client_mail[80];
    p->next = NULL;
    int t = 0;
    for (int i = 0; i < sizeof(client_name); i++) {
        if (client_name[i] == L' ')
            break;
        t+=2;
    }
    
    wcscpy(client_mail, L"\\\\");
    if(LOCAL_MODE)wcsncat(client_mail, client_name, t); else wcscat(client_mail, L".");
    wcscat(client_mail, L"\\mailslot\\");
    wcscat(client_mail, client_name + t);
    wcscpy(p->client_name, client_name + t);
    struct client_base* sending_databases = head;
    while (sending_databases) {
        if (wcscmp(sending_databases->client_name, client_name + t) == 0) {
            printf("попытка копирования %ws\n", sending_databases->client_name);
            free(p);
            return;
        }
        sending_databases = sending_databases->next;
    }

    p->client_File = CreateFile(client_mail, GENERIC_ALL, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (p->client_File == INVALID_HANDLE_VALUE) { printf("Ошибка создания адреса клиента!"); return; }

    wcscat(client_mail, L"chek");
    p->MailFileChek = CreateFile(client_mail, GENERIC_ALL, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    if (p->MailFileChek == INVALID_HANDLE_VALUE) { printf("Ошибка создания адреса клиента!"); return; }

    if (!WriteFile(p->client_File, L"Подключено", sizeof(L"Подключено"), NULL, NULL)) { printf("\nОшибка отправки!"); return; }
    if (head == NULL && p != NULL) {
        head = p;
        last = p;
    }
    else if (head != NULL && p != NULL) {
        last->next = p;
        last = p;
    }
    sending_databases = head;
    wchar_t buffer[100];
    while (head != last and sending_databases != last) {
        ZeroMemory(buffer, 100);
        swprintf(buffer, sizeof(buffer), L"/new user ");
        swprintf(buffer + wcslen(buffer), sizeof(buffer) - wcslen(buffer), sending_databases->client_name);
        if (!WriteFile(p->client_File, buffer, wcslen(buffer) * sizeof(wchar_t) + 2, NULL, NULL)) printf("Error!\n");

        ZeroMemory(buffer, 100);
        swprintf(buffer, sizeof(buffer), L"/new user ");
        swprintf(buffer + wcslen(buffer), sizeof(buffer) - wcslen(buffer), p->client_name);
        if (!WriteFile(sending_databases->client_File, buffer, wcslen(buffer) * sizeof(wchar_t) + 2, NULL, NULL)) printf("Error!\n");
        sending_databases = sending_databases->next;
    }
}
//добавление новых клиентов в базу данных
void message_redirection(wchar_t message[400]) {
    int t = 0;
    for (int i = 0; i < sizeof(message); i++) {
        if (message[i] == L'(')
            break;
        t++;
    }
    wchar_t name_recipient[15];
    ZeroMemory(name_recipient, 15);
    wcsncpy(name_recipient, message, t);
    wcscpy(message, message + t);

    struct client_base* sending_databases = head;
    wchar_t buffer[190];
    ZeroMemory(buffer, 190);
    //swprintf(buffer, sizeof(buffer) - wcslen(buffer), message);
    swprintf(buffer, sizeof(buffer) - wcslen(buffer), message);
    if (wcscmp(name_recipient, L"ALL") != 0){
        while (sending_databases) {
            if (wcscmp(sending_databases->client_name, name_recipient) == 0) {
                if (!WriteFile(sending_databases->client_File, buffer, wcslen(buffer) * sizeof(wchar_t) + 2, NULL, NULL)) printf(" Error!\n");
                printf("\n");
                break;
            }
            sending_databases = sending_databases->next;
        }
        return;
    }else{
        t = 0;
        for (int i = 0; i < sizeof(message); i++) {
            if (message[i] == L')')
                break;
            t++;
        }
        wchar_t name_sender[20];
        ZeroMemory(name_sender, 20);
        wcsncpy(name_sender, message+1, t-1);
        while (sending_databases) {
            if (wcscmp(sending_databases->client_name, name_sender) != 0) {
                if (!WriteFile(sending_databases->client_File, buffer, wcslen(buffer) * sizeof(wchar_t) + 2, NULL, NULL)) printf(" Error!\n");
            }
            sending_databases = sending_databases->next;
        }
        return;
    }
}
//добавление новых клиентов в базу данных
void del_client(wchar_t* suicide) {
    if (head == NULL) return;
    struct client_base* helper1;
    if (wcscmp(head->client_name, suicide + 7) == 0)
        if (head == last) {
            free(head);
            head = NULL;
            last = NULL;
            return;
        }
        else {
            struct client_base* helper1 = head;
            head = head->next;
            free(helper1);
        }
    else{
        helper1 = head;
        struct client_base* helper2 = head->next;
        while (helper2 != last) {
            if (wcscmp(helper2->client_name, suicide + 7) == 0) {
                helper1->next = helper1->next->next;
                free(helper2);
                break;
            }
            else {
                helper2 = helper2->next;
                helper1 = helper1->next;
            }
        }
        if (wcscmp(helper2->client_name, suicide + 7) == 0) {
            helper1->next = NULL;
            free(helper2);
        }
    }
    helper1 = head;
    while (helper1 != NULL) {
        if (!WriteFile(helper1->client_File, suicide, wcslen(suicide) * sizeof(wchar_t), NULL, NULL)) printf("Error!\n");
        helper1 = helper1->next;
    }
}
//нить приема сообщений
DWORD WINAPI receiving_thread(LPVOID lpParam){
    DWORD CurrentMessageLenght;
    wchar_t  CurrenMessage[400];
    while (bWorking) {
        GetMailslotInfo((HANDLE)lpParam, NULL, &CurrentMessageLenght, NULL, NULL);
        if (CurrentMessageLenght != MAILSLOT_NO_MESSAGE) {
            ReadFile((HANDLE)lpParam, CurrenMessage, CurrentMessageLenght, NULL, NULL);
            printf("%ws\n", CurrenMessage);
            if (wcsncmp(CurrenMessage, L"/namePC ", 8) == 0) add_client(CurrenMessage + 8);
            if (wcsncmp(CurrenMessage, L"/soob ", 6) == 0) message_redirection(CurrenMessage + 6);
            if (wcsncmp(CurrenMessage, L"/close ", 7) == 0) {del_client(CurrenMessage); del = FALSE;}
            
            ZeroMemory(CurrenMessage, sizeof(CurrenMessage));
        }
        Sleep(20);
    }
    return 0;
}
//нить поддержания сети у клиента
DWORD WINAPI chek_thread(LPVOID lpParam){

    DWORD CurrentMessageLenght;
    struct client_base* sending_databases;
    while (bWorking) {
        if(head){
            sending_databases = head;
            while (sending_databases) {
                //printf("второй %ws\n", sending_databases->client_name);
                if(del) if (!WriteFile(sending_databases->MailFileChek, L"serv", wcslen(L"serv") * sizeof(wchar_t) + 2, NULL, NULL)) printf("Error!\n");
                sending_databases = sending_databases->next;
            }
            del = TRUE;
        }
        Sleep(50);
    }
    return 0;
}

int main()
{
    setlocale(LC_ALL, "Russian");

    HANDLE MailSlotHandle = CreateMailslot(MNAME, 0, 1000, 0);

    if (INVALID_HANDLE_VALUE == MailSlotHandle) { printf("Error!\n"); return 1; }
    
    HANDLE ReceivingThread = CreateThread(NULL, 0, receiving_thread, MailSlotHandle, NULL, NULL);
    HANDLE chek_Thread = CreateThread(NULL, 0, chek_thread, (LPVOID)0, NULL, NULL);

    while (TRUE) {
        if (_getch() == 27) {
            bWorking = FALSE;
            break;
        }
    }
    
    CloseHandle(MailSlotHandle);
    CloseHandle(ReceivingThread);
    CloseHandle(chek_Thread);
    return 0;
}

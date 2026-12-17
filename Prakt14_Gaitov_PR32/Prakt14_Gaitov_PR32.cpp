#include <iostream>
#include <windows.h>
#include <conio.h>

using namespace std;

#define MAX_LOGS 1000
#define MAX_TEXT 128

struct LogRecord {
    DWORD threadId;
    int priority;
    DWORD tick;
    char message[MAX_TEXT];
};

struct LogBuffer {
    LogRecord records[MAX_LOGS];
    LONG index;
};

LogBuffer logBuffer;
CRITICAL_SECTION CS;

DWORD WINAPI Add_Log(LPVOID priority) {
    srand(time(0));

    for (int i = 0; i < 500; i++) {
        LogRecord rec;
        rec.threadId = GetCurrentThreadId();
        rec.priority = (int)priority;
        rec.tick = GetTickCount();

        sprintf_s(rec.message, "ПОТОК %i", logBuffer.index);

        EnterCriticalSection(&CS);

        if (logBuffer.index < MAX_LOGS) {
            logBuffer.records[logBuffer.index] = rec;
            Sleep(1);
            logBuffer.index++;
        }

        LeaveCriticalSection(&CS);

        int t = 10 + rand() % 90;
        Sleep(t);
    }
    return 0;
}

DWORD WINAPI Print_Log(LPVOID priority) {
    srand(time(0));

    for (int i = 0; i < 200; i++) {
        EnterCriticalSection(&CS);

        LONG last_i = logBuffer.index - 1;

        for (int i = 0; i < 5; i++) {
            LONG current_i = last_i - i;

            if (current_i < 0) {
                break;
            }

            cout << "ID потока: " << logBuffer.records[current_i].threadId;
            cout << " | Приоритет: " << logBuffer.records[current_i].priority;
            cout << " | Сообщение: " << logBuffer.records[current_i].message;
            cout << " | Время: " << GetTickCount() - logBuffer.records[current_i].tick << " мс" << endl;
        }

        cout << "\n\n";

        LeaveCriticalSection(&CS);

        Sleep(100);
    }
    return 0;
}


int main()
{
    setlocale(LC_ALL, "RUSSIAN");

    SetProcessAffinityMask(GetCurrentProcess(), 1);

    logBuffer.index = 0;

    InitializeCriticalSection(&CS);

    srand(time(0));
    HANDLE hT1 = CreateThread(NULL, 0, Add_Log, (LPVOID)THREAD_PRIORITY_HIGHEST, 0, NULL);
    srand(time(0));
    HANDLE hT2 = CreateThread(NULL, 0, Add_Log, (LPVOID)THREAD_PRIORITY_NORMAL, 0, NULL);
    srand(time(0));
    HANDLE hT3 = CreateThread(NULL, 0, Add_Log, (LPVOID)THREAD_PRIORITY_BELOW_NORMAL, 0, NULL);
    srand(time(0));
    HANDLE hT4 = CreateThread(NULL, 0, Print_Log, NULL, 0, NULL);

    SetThreadPriority(hT1, THREAD_PRIORITY_HIGHEST);
    SetThreadPriority(hT2, THREAD_PRIORITY_NORMAL);
    SetThreadPriority(hT3, THREAD_PRIORITY_BELOW_NORMAL);
    SetThreadPriority(hT4, THREAD_PRIORITY_LOWEST);

    WaitForSingleObject(hT1, 30000);
    WaitForSingleObject(hT2, 30000);
    WaitForSingleObject(hT3, 30000);
    WaitForSingleObject(hT4, 30000);

    CloseHandle(hT1);
    CloseHandle(hT2);
    CloseHandle(hT3);
    CloseHandle(hT4);

    DeleteCriticalSection(&CS);

    int T1 = 0; 
    int T2 = 0; 
    int T3 = 0;
    int lost = 0;

    for (LONG i = 0; i < logBuffer.index; i++) {
        if (logBuffer.records[i].threadId != 0) {
            if (logBuffer.records[i].priority == THREAD_PRIORITY_HIGHEST) T1++;
            else if (logBuffer.records[i].priority == THREAD_PRIORITY_NORMAL) T2++;
            else if (logBuffer.records[i].priority == THREAD_PRIORITY_BELOW_NORMAL) T3++;
        }
        else lost++;
    }

    cout << "T1: " << T1 << endl;
    cout << "T2: " << T2 << endl;
    cout << "T3: " << T3 << endl;

    cout << "Общее кол-во записей: " << logBuffer.index << endl;
    cout << "Потерянное кол-во записей: " << lost << endl;

    _getch();
    return 0;
}
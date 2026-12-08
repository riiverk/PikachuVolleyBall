#pragma once
#include "Common.h"

// Test executable only: production sources and executables keep their Windows APIs.
HANDLE WINAPI SubmissionCreateThread(LPSECURITY_ATTRIBUTES, SIZE_T,
    LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
int WSAAPI SubmissionSend(SOCKET, const char*, int, int);

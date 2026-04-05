#define DEFAULT_PORT "27015"
#define DEFAULT_BUFLEN 512
#include <iostream>
#include<winsock2.h>
#include<Windows.h>
#include<WS2tcpip.h>
#include<iphlpapi.h>
#include<vector>
struct addrinfo *result = NULL, *ptr = NULL, hints;
SOCKET ListenSocket = INVALID_SOCKET;
int iResult;
WSADATA wsaData;
using namespace std;
//int iSendResult;

int iSendResult;
int recvbuflen = DEFAULT_BUFLEN;
#pragma comment(lib,"Ws2_32.lib")
vector<HANDLE>threadClient;
vector<SOCKET> mClientov;
HANDLE ExitServer;


int countsUse = 0;
DWORD WINAPI ExServer(LPVOID D) {
    WaitForSingleObject(ExitServer, INFINITE);
    //counts++;
    return 0;
}
DWORD WINAPI ClientNow(LPVOID D) {
char recvbuf[DEFAULT_BUFLEN];
    countsUse++;
        char clientName[50];

        SOCKET ClientSocket = (SOCKET)D;
        iResult = recv(ClientSocket, recvbuf, recvbuflen, 0);

        if (iResult > 0) {
            recvbuf[iResult] = '\0';
            strcpy_s(clientName, sizeof(clientName), recvbuf);
            printf("[SERVER] %s подключился\n", clientName);
        }
     
        do {
            iResult = recv(ClientSocket, recvbuf, recvbuflen, 0);

            if (iResult > 0) {
                recvbuf[iResult] = '\0';

              
                if (strcmp(recvbuf, "/users") == 0) {
                    char userList[1024] = "========== ПОЛЬЗОВАТЕЛИ ==========\n";

                    if (mClientov.size() == 0) {
                        strcat_s(userList, sizeof(userList), "Нет активных пользователей\n");
                    }
                    else {
                        int index = 1;
                        for (SOCKET s : mClientov) {
                            char line[100];
                            sprintf_s(line, sizeof(line), "%d. Клиент: %d\n", index++, s);
                            strcat_s(userList, sizeof(userList), line);
                        }
                    }
                    strcat_s(userList, sizeof(userList), "====================================\n");

                    send(ClientSocket, userList, (int)strlen(userList), 0);

                  
                    printf("[%s] запросил список пользователей\n", clientName);
                }
                else {
                 

                 
                    printf("[%s]: %s\n", clientName, recvbuf);

                     char fullMessage[1024];
                    sprintf_s(fullMessage, sizeof(fullMessage), "[%s]: %s", clientName, recvbuf);

                      for (SOCKET s : mClientov) {
                        iSendResult = send(s, fullMessage, (int)strlen(fullMessage), 0);
                        if (iSendResult == SOCKET_ERROR) {
                            printf("send failed to socket %d: %d\n", s, WSAGetLastError());
                        }
                    }
                }
            }
            else if (iResult == 0) {
                printf("Клиент %s отключился\n", clientName);
                break;
            }
            else {
                printf("recv failed: %d\n", WSAGetLastError());
                closesocket(ClientSocket);
                WSACleanup();
                return 1;
            }

        } while (iResult > 0);
    iResult = shutdown(ClientSocket, SD_SEND);
    if (iResult == SOCKET_ERROR) {
        printf("shutdown failed %d\n", WSAGetLastError());
        closesocket(ClientSocket);
        WSACleanup();
        return 1;
    }

}
int main()
{
    setlocale(0, "rus");
    ExitServer = CreateEvent(NULL, FALSE, FALSE, NULL);
    iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed: %d\n", iResult);
        WSACleanup();
        return 1;

    }
    ZeroMemory(&hints, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    hints.ai_flags = AI_PASSIVE;

    iResult = getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
    if (iResult != 0) {
        printf("getaddrinfo failed %d\n", iResult);
        WSACleanup();
        return 1;
    }
     
    ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (ListenSocket == INVALID_SOCKET) {
        printf("Error at socket(): %ld\n", WSAGetLastError());
        freeaddrinfo(result);
        WSACleanup();
        return 1;
    }
    printf("токен прослушивается \n");
     
    iResult = bind(ListenSocket, result->ai_addr, (int)result->ai_addrlen);

    if (iResult == SOCKET_ERROR) {
        printf("bind failed with error %d\n", WSAGetLastError());
        freeaddrinfo(result);
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }
    printf("сокет привязан!\n");
    //прослушивание сокета
    if (listen(ListenSocket, SOMAXCONN) == SOCKET_ERROR) {
        printf("Listen failed with error %ld\n",WSAGetLastError());
        closesocket(ListenSocket);
        WSACleanup();
        return 1;
    }
    printf("проверка на слух\n");
    while (true) {
        SOCKET ClientSocket; //прием данных
        //принятие сокета
        ClientSocket = INVALID_SOCKET;
        ClientSocket = accept(ListenSocket, NULL, NULL);
        HANDLE hThread = CreateThread(NULL, NULL, ClientNow, (LPVOID)ClientSocket, NULL, NULL);
      
        if (ClientSocket == INVALID_SOCKET) {
            printf("accept failed: %d\n", WSAGetLastError());
            closesocket(ListenSocket);
            WSACleanup();
            return 1;
        }
        else {
            mClientov.push_back(ClientSocket);
            threadClient.push_back(hThread);
        }
        //if (counts > 0) break;
    }
     
    
    
    //получение и отправка данных

    //do {
    //    iResult = recv(ClientSocket, recvbuf, recvbuflen, 0);
    //    if (iResult > 0) {
    //        recvbuf[iResult] = '\0';
    //         printf("Сообщение от клиента: %s\n", recvbuf);
    //        printf("Bytes received: %d\n", iResult);
    //        iSendResult = send(ClientSocket, recvbuf, iResult, 0);
    //        if (iSendResult == SOCKET_ERROR) {
    //            printf("send failed %d\n", WSAGetLastError());
    //            closesocket(ClientSocket);
    //            WSACleanup();
    //            return 1;
    //        }
    //        printf("Bytes sent: %d\n", iSendResult);
    //        //printf("Bytes sent: %d\n", recvbuf);
    //    }
    //    else if (iResult == 0)printf("Connection closing..\n");
    //    else {
    //        printf("recv failed: %d\n", WSAGetLastError());
    //        closesocket(ClientSocket);
    //        WSACleanup();
    //        return 1;
    //    }
    //} while (iResult > 0);
    for (int i = 0; i < threadClient.size(); i++)
    {
        CloseHandle(threadClient[i]);
        threadClient.erase(threadClient.begin() + i);
    }
    for (int i = 0; i < mClientov.size(); i++)
    {
        closesocket(mClientov[i]);
        mClientov.erase(mClientov.begin() + i);
    }
    CloseHandle(ExitServer);
  
    closesocket(ListenSocket);
    freeaddrinfo(result);
    WSACleanup();
    return 0;
}


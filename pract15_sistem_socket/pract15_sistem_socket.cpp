#define WIN32_LEAN_AND_MEAN
#define DEFAULT_PORT "27015"
#define DEFAULT_BUFLEN 512

#include <iostream>
#include<winsock2.h>
#include<Windows.h>
#include<WS2tcpip.h>
#include<iphlpapi.h>
char HostName = system("hostname");
using namespace std;
int iResult;
#pragma comment(lib,"Ws2_32.lib")

HANDLE WaitCommandForExit;
SOCKET ConnectSocket = INVALID_SOCKET;
char recvbuf[DEFAULT_BUFLEN];
int recvbuflen = DEFAULT_BUFLEN;

DWORD WINAPI RecoedMessages(LPVOID S) {
	cout << "\n=  Введите ваше имя:  =" << endl;
	char userName[50];
	cout << "Имя: ";
	cin >> userName;

	// Отправляем имя на сервер
	send(ConnectSocket, userName, (int)strlen(userName), 0);

	cout << "\n=  Напишите свое первое сообщение!  =" << endl;

	while (true) {
		char cs[256];
		char* ss = cs;
		cout << "-> ";
		Sleep(500);
		cin >> ss;

		if (ss[0] == '/') {
			if (strcmp(ss, "/users") == 0) {
				send(ConnectSocket, "/users", (int)strlen("/users"), 0);
			}
			else if (strcmp(ss, "/exit") == 0) {	
				SetEvent(WaitCommandForExit);
			}
			else {
				cout << "Неизвестная команда, попробуйте снова!" << endl;
			}
		}
		else {
			iResult = send(ConnectSocket, ss, (int)strlen(ss), 0);

			if (iResult == SOCKET_ERROR) {
				printf("send failed: %d\n", WSAGetLastError());
				closesocket(ConnectSocket);
				WSACleanup();
				return 1;
			}
		}
	}
}

DWORD WINAPI WaitCommand(LPVOID lp) {
	int cou=0;
	while (true) {
		do {
			iResult = recv(ConnectSocket, recvbuf, recvbuflen, 0);
			if (iResult > 0) {
				recvbuf[iResult] = '\0';        
				for (int i = 0; i < iResult; i++)
				{
					if (recvbuf[i] == '=') {
						cou++;
					}
				}
				if (recvbuf[0] == '/' ||cou > 0) {

					printf(": %s\n", recvbuf);
				}
			
			}
				
			else if (iResult == 0)		printf("Connection closed\n");
			else printf("recv failed %d\n", WSAGetLastError());
		} while (iResult > 0);

	}
}


int main(int argc, char* argv[])
{
	WaitCommandForExit = CreateEvent(NULL, FALSE, FALSE, NULL);
	
	
	WSADATA wsaData;
	
	setlocale(0, "rus");
	//Инициализация сокета
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
	if (iResult != 0) {
		printf("WSAStartup failed: %d", iResult);
		WSACleanup();
		return 1;

	}
	//Создание сокета для клиента
	struct addrinfo *result = NULL, *ptr = NULL, hints;
	ZeroMemory(&hints, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;
	printf("Инициализация пройдена");
	//создание сокета для клиента
	iResult = getaddrinfo(argv[1], DEFAULT_PORT, &hints, &result);

	if (iResult != 0) {
		printf("getaddrinfo failed: %d", iResult);
		WSACleanup();
		return 1;
	}
	printf("Cоздание сокета успешна");
	//Создание сокета для клиента
	ptr = result;
	ConnectSocket = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
	if (ConnectSocket == INVALID_SOCKET) {
		printf("error socket invalid: %id", WSAGetLastError());
		freeaddrinfo(result);
		WSACleanup();
		return 0;
	}
	printf("Создание сокета для клиента успешна");
	//подключение к сокету
	iResult = connect(ConnectSocket, ptr->ai_addr, (int)ptr->ai_addrlen);
	if (iResult == SOCKET_ERROR) {
		closesocket(ConnectSocket);
		ConnectSocket = INVALID_SOCKET;
		
	}

	printf("\n");
	printf("подключение к сокету");


	HANDLE RecordData;
	RecordData = CreateThread(NULL, NULL, RecoedMessages, &iResult, NULL, NULL);

	//отправка данных на клиент
	//iResult = send(ConnectSocket, sendbuf, (int)strlen(sendbuf), 0);
	//if (iResult == SOCKET_ERROR) {
	//	printf("send failed: %d\n", WSAGetLastError()); // можно проверять до отправки сообщений на команды и заходить в условие 
	//	closesocket(ConnectSocket); WSACleanup();
	//	return 1;
	//}
	//printf("получилось");


	// закрытие соединения для отправки
	/*iResult = shutdown(ConnectSocket, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		printf("shutdown failed %d\n", WSAGetLastError());
		closesocket(ConnectSocket);
		WSACleanup();
		return 1;
	}*/
	HANDLE recodInBuflen;
	recodInBuflen = CreateThread(NULL, NULL, WaitCommand, &iResult, NULL, NULL);
	//получение данных от сервера
	/*do {
		iResult = recv(ConnectSocket, recvbuf, recvbuflen,0);
		if (iResult > 0)printf("Bytes received: %d\n", iResult);
		else if (iResult == 0)		printf("Connection closed\n");
		else printf("recv failed %d\n", WSAGetLastError());
	} while (iResult > 0);*/
	WaitForSingleObject(WaitCommandForExit,INFINITE);



	//iResult = shutdown(ConnectSocket, SD_SEND);
	//if (iResult == SOCKET_ERROR) {
	//	printf("shutdown failed %d\n", WSAGetLastError());
	//	closesocket(ConnectSocket);
	//	WSACleanup();
	//	return 1;
	//}




	//отключение от клиента
	iResult = shutdown(ConnectSocket, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		printf("shutdown failed %d\n", WSAGetLastError());
		closesocket(ConnectSocket);
		WSACleanup();
		return 1;
	}
	CloseHandle(WaitCommandForExit);
	CloseHandle(RecordData);
	CloseHandle(recodInBuflen);
	closesocket(ConnectSocket);
	ConnectSocket = INVALID_SOCKET;
	freeaddrinfo(result);
	WSACleanup();
	return 0;
}



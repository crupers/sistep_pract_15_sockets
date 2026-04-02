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
int main(int argc, char* argv[])
{
	SOCKET ConnectSocket = INVALID_SOCKET;
	const char* sendbuf = "this is a test";
	WSADATA wsaData;
	char recvbuf[DEFAULT_BUFLEN];
	int recvbuflen = DEFAULT_BUFLEN;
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

	//отправка данных на клиент
	iResult = send(ConnectSocket, sendbuf, (int)strlen(sendbuf), 0);
	if (iResult == SOCKET_ERROR) {
		printf("send failed: %d\n", WSAGetLastError());
		closesocket(ConnectSocket); WSACleanup();
		return 1;
	}
	printf("получилось");

	// закрытие соединения для отправки
	iResult = shutdown(ConnectSocket, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		printf("shutdown failed %d\n", WSAGetLastError());
		closesocket(ConnectSocket);
		WSACleanup();
		return 1;
	}
	//получение данных от сервера
	do {
		iResult = recv(ConnectSocket, recvbuf, recvbuflen,0);
		if (iResult > 0)printf("Bytes received: %d\n", iResult);
		else if (iResult == 0)		printf("Connection closed\n");
		else printf("recv failed %d\n", WSAGetLastError());
	} while (iResult > 0);


	//отключение от клиента
	iResult = shutdown(ConnectSocket, SD_SEND);
	if (iResult == SOCKET_ERROR) {
		printf("shutdown failed %d\n", WSAGetLastError());
		closesocket(ConnectSocket);
		WSACleanup();
		return 1;
	}

	closesocket(ConnectSocket);
	ConnectSocket = INVALID_SOCKET;
	freeaddrinfo(result);
	WSACleanup();


	return 0;
}



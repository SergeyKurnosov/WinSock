#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN   // только при поделючении #include<Windows.h>

#endif // !WIN32_LEAN_AND_MEAN   // только при поделючении #include<Windows.h>

#include<Windows.h>
#include<WinSock2.h>
#include<ws2tcpip.h>
#include<iphlpapi.h>
#include<iostream>
using namespace std;

#pragma comment(lib, "WS2_32.lib")

#define DEFAULT_PORT	"27015"
#define BUFFER_LENGTH	32 * 1024

VOID Receive(SOCKET connect_socket);
VOID Send(SOCKET connect_socket);
COORD coord_for_messages(BOOL left, CONST CHAR message[]);
CHAR send_buffer[BUFFER_LENGTH] = "Hello Server, I am client";

int main()
{
	setlocale(LC_ALL, "");
	cout << "Hello Winsock" << endl;

	INT iResult = 0;
	DWORD dwLastError = 0;

	//0) Инициализация WinSock:
	WSADATA wsaData;
	iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);  // MAKEWORD(2,2) задает версию WinSock
	if (iResult != 0)
	{
		cout << "WSAStartup failed: " << iResult << endl;
		return iResult;
	}
	//1) сщздаем переменные для хранения информации о сокете 
	addrinfo* result = NULL;
	addrinfo* ptr = NULL;
	addrinfo hints;
	ZeroMemory(&hints, sizeof(hints));
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	//2) задаем информацию о сервере к которому будем подключаться 
	iResult = getaddrinfo("127.0.0.1", DEFAULT_PORT, &hints, &result);
	if (iResult != 0)
	{
		cout << "getaddrinfo failed: " << iResult << endl;
		WSACleanup();
		return iResult;
	}

	//3) создаем сокет для подключения к серверу
	ptr = result;
	SOCKET connect_socket = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
	if (connect_socket == INVALID_SOCKET)
	{
		dwLastError = WSAGetLastError();
		cout << "Socket error: " << dwLastError << endl;
		freeaddrinfo(result);
		WSACleanup();
		return dwLastError;
	}

	//4) подключаемся к серверу
	iResult = connect(connect_socket, ptr->ai_addr, (INT)ptr->ai_addrlen);
	if (iResult == SOCKET_ERROR)
	{
		dwLastError = WSAGetLastError();
		cout << "Connection error: " << dwLastError << endl;
		closesocket(connect_socket);
		freeaddrinfo(result);
		WSACleanup();
		return dwLastError;
	}

	// Создаем поток который будет принимать сообщения от сервера
	DWORD dwThreadID = 0;
	HANDLE hRecvThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)Receive, (LPVOID)connect_socket, 0, &dwThreadID);
	HANDLE hSendThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)Send, (LPVOID)connect_socket, 0, &dwThreadID);

	//5) отправляем данные на сервер
	cout << "Введите сообщение: ";
	do
	{

	} while (strstr(send_buffer, "exit") == 0 && strstr(send_buffer, "quit") == 0);
	//	} while (strcmp(send_buffer, "exit") != 0 && strcmp(send_buffer, "quit") != 0);
	CloseHandle(hRecvThread);
	CloseHandle(hSendThread);
	//7) Disconnect client / отключение сервера
	send(connect_socket, "quit", 4, 0);
	iResult = shutdown(connect_socket, SD_SEND);
	if (iResult == SOCKET_ERROR)
	{
		dwLastError = WSAGetLastError();
		cout << "Shutdown failed with error: " << dwLastError << endl;

	}
	closesocket(connect_socket);
	freeaddrinfo(result);
	WSACleanup();

	return dwLastError;
}

VOID Receive(SOCKET connect_socket)
{
	INT iResult = 0;
	CHAR recv_buffer[BUFFER_LENGTH] = {};
	do
	{

		iResult = recv(connect_socket, recv_buffer, BUFFER_LENGTH, 0);

		if (iResult > 0)
		{
			CONSOLE_SCREEN_BUFFER_INFO csbi;
			HANDLE hStdOut = GetStdHandle(STD_OUTPUT_HANDLE);
			GetConsoleScreenBufferInfo(hStdOut, &csbi);
			int columns = csbi.srWindow.Right - csbi.srWindow.Left + 1;
			int rows = csbi.dwCursorPosition.Y;
			SHORT x = columns - (static_cast<int>(strlen(recv_buffer)) + 15), y = rows + 2;

			SetConsoleCursorPosition(hStdOut, { x, y, });
			y += 1;
			cout << iResult << " Bytes received\n";
			SetConsoleCursorPosition(hStdOut, { x, y, });
			cout << "Message: " << recv_buffer << "\n";
			ZeroMemory(recv_buffer, BUFFER_LENGTH);
		}
		else if (iResult == 0)cout << "Connection closed" << endl;
		else cout << "Receive failed with error: " << WSAGetLastError() << endl;

		cout << "Введите сообщение: ";
	} while (iResult > 0);
}

VOID Send(SOCKET connect_socket)
{
	INT iResult = 0;
	//CHAR send_buffer[BUFFER_LENGTH] = {};
	do
	{
		SetConsoleCP(1251);
		cin.getline(send_buffer, BUFFER_LENGTH);
		SetConsoleCP(866);
		send(connect_socket, send_buffer, BUFFER_LENGTH, 0);

	} while (strstr(send_buffer, "exit") == 0 && strstr(send_buffer, "quit") == 0);
}



#define WIN32_LEAN_AND_MEAN

#include <cstdio>
#include <cstdlib>
#include <handleapi.h>
#include <mswsock.h>
#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>

#define DEFAULT_BUFLEN 65536
#define DEFAULT_PORT "27015"

int wmain(int argc, const wchar_t* argv[])
{
  if (argc < 2)
  {
    printf("Invalid count of arguments\n");
    return 1;
  }

  WSADATA wsaData;
  int iResult;

  SOCKET ListenSocket = INVALID_SOCKET;
  SOCKET ClientSocket = INVALID_SOCKET;

  struct addrinfo* result = NULL;
  struct addrinfo hints;

  // Initialize Winsock
  iResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
  if (iResult != 0)
  {
    printf("WSAStartup failed with error: %d\n", iResult);
    return 1;
  }

  ZeroMemory(&hints, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  hints.ai_flags = AI_PASSIVE;

  // Resolve the server address and port
  iResult = getaddrinfo(NULL, DEFAULT_PORT, &hints, &result);
  if (iResult != 0)
  {
    printf("getaddrinfo failed with error: %d\n", iResult);
    WSACleanup();
    return 1;
  }

  // Create a SOCKET for the server to listen for client connections.
  ListenSocket = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
  if (ListenSocket == INVALID_SOCKET)
  {
    printf("socket failed with error: %d\n", WSAGetLastError());
    freeaddrinfo(result);
    WSACleanup();
    return 1;
  }

  // Setup the TCP listening socket
  iResult = bind(ListenSocket, result->ai_addr, static_cast< int >(result->ai_addrlen));
  if (iResult == SOCKET_ERROR)
  {
    printf("bind failed with error: %d\n", WSAGetLastError());
    freeaddrinfo(result);
    closesocket(ListenSocket);
    WSACleanup();
    return 1;
  }

  freeaddrinfo(result);

  iResult = listen(ListenSocket, SOMAXCONN);
  if (iResult == SOCKET_ERROR)
  {
    printf("listen failed with error: %d\n", WSAGetLastError());
    closesocket(ListenSocket);
    WSACleanup();
    return 1;
  }

  // Accept a client socket
  ClientSocket = accept(ListenSocket, NULL, NULL);
  if (ClientSocket == INVALID_SOCKET)
  {
    printf("accept failed with error: %d\n", WSAGetLastError());
    closesocket(ListenSocket);
    WSACleanup();
    return 1;
  }

  // No longer need server socket
  closesocket(ListenSocket);

  HANDLE file = CreateFileW(argv[1], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
  if (file == INVALID_HANDLE_VALUE)
  {
    printf("file open error: %lu\n", GetLastError());
    closesocket(ClientSocket);
    WSACleanup();
    return 1;
  }

  char buf[DEFAULT_BUFLEN];
  int received = 0;
  while (true)
  {
    received = recv(ClientSocket, buf, sizeof(buf), 0);
    if (received > 0)
    {
      DWORD written = 0;
      if (!WriteFile(file, buf, static_cast< DWORD >(received), &written, NULL))
      {
        printf("file write error: %lu\n", GetLastError());
        CloseHandle(file);
        closesocket(ClientSocket);
        WSACleanup();
        return 1;
      }
      else if (written != static_cast< DWORD >(received))
      {
        printf("file is not fully written\n");
        CloseHandle(file);
        closesocket(ClientSocket);
        WSACleanup();
        return 1;
      }
    }
    else if (!received)
    {
      printf("file has been recorded\n");
      break;
    }
    else
    {
      printf("recv failed with error: %d\n", WSAGetLastError());
      CloseHandle(file);
      closesocket(ClientSocket);
      WSACleanup();
      return 1;
    }
  }

  CloseHandle(file);

  // shutdown the connection since we're done
  iResult = shutdown(ClientSocket, SD_SEND);
  if (iResult == SOCKET_ERROR)
  {
    printf("shutdown failed with error: %d\n", WSAGetLastError());
    closesocket(ClientSocket);
    WSACleanup();
    return 1;
  }

  // cleanup
  closesocket(ClientSocket);
  WSACleanup();

  return 0;
}

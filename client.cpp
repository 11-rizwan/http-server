#include <iostream>
#include <string>
#include <WinSock2.h>
#include <ws2tcpip.h>
#include "Http_Parser/http_parser_client.h"


int main()
{
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0)
    {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }

    struct addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo* result = nullptr;
    if (getaddrinfo("127.0.0.1", "8080", &hints, &result) != 0)
    {
        std::cerr << "getaddrinfo failed" << std::endl;
        WSACleanup();
        return 1;
    }

    SOCKET socket_handle = INVALID_SOCKET;
    for (struct addrinfo* ptr = result; ptr != nullptr; ptr = ptr->ai_next)
    {
        socket_handle = socket(ptr->ai_family, ptr->ai_socktype, ptr->ai_protocol);
        if (socket_handle == INVALID_SOCKET)
        {
            continue;
        }

        if (connect(socket_handle, ptr->ai_addr, static_cast<int>(ptr->ai_addrlen)) == SOCKET_ERROR)
        {
            closesocket(socket_handle);
            socket_handle = INVALID_SOCKET;
            continue;
        }

        break;
    }

    freeaddrinfo(result);

    if (socket_handle == INVALID_SOCKET)
    {
        std::cerr << "Unable to connect to server" << std::endl;
        WSACleanup();
        return 1;
    }

    const char* request =
        "GET / HTTP/1.1\r\n"
        "Host: 127.0.0.1:8080\r\n"
        "Connection: close\r\n"
        "\r\n";

    int total_bytes = static_cast<int>(std::string(request).size());
    int bytes_sent = 0;
    while (bytes_sent < total_bytes)
    {
        int send_result = send(socket_handle, request + bytes_sent, total_bytes - bytes_sent, 0);
        if (send_result == SOCKET_ERROR || send_result == 0)
        {
            std::cerr << "Send failed" << std::endl;
            closesocket(socket_handle);
            WSACleanup();
            return 1;
        }
        bytes_sent += send_result;
    }

    std::string raw_response;
    char buffer[4096];
    int bytes_received = 0;
    while ((bytes_received = recv(socket_handle, buffer, sizeof(buffer) - 1, 0)) > 0)
    {
        buffer[bytes_received] = '\0';
        raw_response.append(buffer, bytes_received);
    }

    if (bytes_received == SOCKET_ERROR)
    {
        std::cerr << "Receive failed" << std::endl;
        closesocket(socket_handle);
        WSACleanup();
        return 1;
    }

    HttpRequest http_response = httpparserclient(raw_response,"GET");
    std::cout << "HTTP status: " << http_response.version << " "
              << http_response.statuscode << " "
              << http_response.statusMessage << std::endl;
    std::cout << "live in: " << http_response.Host << std::endl;

    closesocket(socket_handle);
    WSACleanup();
    return 0;
}

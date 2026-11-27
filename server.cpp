#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <fstream>
#include <sstream>
std::string html(){
    std::ifstream file("index.html");
    std::stringstream buffer;
    buffer<<file.rdbuf();
    std::string html = buffer.str();
    return html;
}
std::string read_request(SOCKET client_socket)
{
    std::string request;
    char buffer[1024];

    while (true)
    {
        int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
        if (bytes_received > 0)
        {
            request.append(buffer, bytes_received);
            if (request.find("\r\n\r\n") != std::string::npos)
            {
                break;
            }
        }
        else if (bytes_received == 0)
        {
            break;
        }
        else
        {
            throw std::runtime_error("Failed to read request");
        }
    }

    return request;
}

int main()
{
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0)
    {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }

    SOCKET listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket == INVALID_SOCKET)
    {
        std::cerr << "Socket creation failed: " << WSAGetLastError() << std::endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in server_address{};
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(8080);
    server_address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(listen_socket, reinterpret_cast<SOCKADDR*>(&server_address), sizeof(server_address)) == SOCKET_ERROR)
    {
        std::cerr << "Bind failed: " << WSAGetLastError() << std::endl;
        closesocket(listen_socket);
        WSACleanup();
        return 1;
    }

    if (listen(listen_socket, SOMAXCONN) == SOCKET_ERROR)
    {
        std::cerr << "Listen failed: " << WSAGetLastError() << std::endl;
        closesocket(listen_socket);
        WSACleanup();
        return 1;
    }

    std::cout << "HTTP server listening on http://127.0.0.1:8080" << std::endl;

    while (true)
    {
        SOCKET client_socket = accept(listen_socket, nullptr, nullptr);
        if (client_socket == INVALID_SOCKET)
        {
            std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
            continue;
        }

        try
        {
            std::string request = read_request(client_socket);
            std::cout << "Received request:\n" << request << std::endl;

            std::string body = html();
            std::ostringstream response;
            response << "HTTP/1.1 200 OK\r\n"
                     << "Content-Type: text/html\r\n"
                     << "Content-Length: " << body.size() << "\r\n"
                     << "Connection: close\r\n"
                     << "\r\n"
                     << body;

            std::string response_text = response.str();
            size_t sent = 0;
            while (sent < response_text.size())
            {
                int bytes_sent = send(client_socket,
                                      response_text.c_str() + sent,
                                      static_cast<int>(response_text.size() - sent),
                                      0);
                if (bytes_sent == SOCKET_ERROR || bytes_sent == 0)
                {
                    break;
                }
                sent += static_cast<size_t>(bytes_sent);
            }
        }
        catch (const std::exception& ex)
        {
            std::cerr << ex.what() << std::endl;
        }

        closesocket(client_socket);
    }

    closesocket(listen_socket);
    WSACleanup();
    return 0;
}

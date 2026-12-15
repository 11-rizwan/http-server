#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <stdexcept>
#include <string>
#include <fstream>
#include <sstream>
#include <thread>
#include <vector>
#include <queue>
#include <functional>
#include <condition_variable>
#include <memory>
#include <mutex>

//Thread Pool creation template

class ThreadPool{
private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;
    std::condition_variable condition;
    std::mutex queueMutex;
    bool stop = false;
public:
    ThreadPool(size_t numthreads){
        for(size_t i=0;i<numthreads;++i){
            workers.emplace_back([this]{
                while(true){
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(queueMutex);

                        condition.wait(lock , [this] { return stop || !tasks.empty();});

                        if(stop && tasks.empty()) return;
                        task = std::move(tasks.front());
                        tasks.pop();
                    }
                    task();
                }
            });

        }

    }
    template<class F>
    void enqueue(F&& task){
        {
        std::lock_guard<std::mutex> lock(queueMutex);
        tasks.emplace(std::forward<F>(task));
        }
        condition.notify_one();
    }
    ~ThreadPool(){
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            stop = true;
        }
        condition.notify_all();
        for(std::thread& worker : workers){
            if(worker.joinable()){
                worker.join();

            }
        }
    }

};
 


std::string load_html(const std::string& filepath) {
    std::ifstream file(filepath, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "[Warning] " << filepath << " not found. Serving fallback HTML.\n";
        return "<h1>404 - index.html not found</h1>";
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}
bool client_wants_close(const std::string& request) {
    std::string lower = request;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return lower.find("connection: close") != std::string::npos;
}

bool read_request(SOCKET client_socket, std::string& buffer_store, std::string& out_request) {
    char buffer[1024];

    while (true) {
        size_t header_end = buffer_store.find("\r\n\r\n");
        if (header_end != std::string::npos) {
            size_t request_len = header_end + 4;
            out_request = buffer_store.substr(0, request_len);
            buffer_store.erase(0, request_len);
            return true;
        }

        int bytes_received = recv(client_socket, buffer, sizeof(buffer), 0);
        if (bytes_received > 0) {
            buffer_store.append(buffer, bytes_received);
        } else {
            return false;
        }
    }
}

void Handle_client(SOCKET client_socket, const std::string& cached_body){
      DWORD timeout_ms = 5000;
      setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO,
               reinterpret_cast<const char*>(&timeout_ms), sizeof(timeout_ms));  
    std::string recv_buffer;
    std::string request;

    while (read_request(client_socket, recv_buffer, request)) {
        bool close_conn = client_wants_close(request);

        // Build HTTP response directly in a pre-sized string (faster than ostringstream)
        std::string header = "HTTP/1.1 200 OK\r\n"
                             "Content-Type: text/html\r\n"
                             "Content-Length: " + std::to_string(cached_body.size()) + "\r\n"
                             "Connection: " + std::string(close_conn ? "close" : "keep-alive") + "\r\n\r\n";

        std::string response_text;
        response_text.reserve(header.size() + cached_body.size());
        response_text.append(header);
        response_text.append(cached_body);

        size_t sent = 0;
        bool send_failed = false;

        while (sent < response_text.size()) {
            int bytes_sent = send(client_socket,
                                  response_text.c_str() + sent,
                                  static_cast<int>(response_text.size() - sent),
                                  0);
            if (bytes_sent == SOCKET_ERROR || bytes_sent == 0) {
                send_failed = true;
                break;
            }
            sent += static_cast<size_t>(bytes_sent);
        }

        if (send_failed || close_conn) {
            break;
        }
    }
    closesocket(client_socket);
}
int main()
{
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0)
    {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }
    const std::string cached_html = load_html("index.html");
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
    unsigned int threadcount = std::thread::hardware_concurrency();
    ThreadPool pool(threadcount > 0 ? threadcount : 4);
    std::cout << "HTTP server listening on http://127.0.0.1:8080" << std::endl;

    while (true)
    {
        
        SOCKET client_socket = accept(listen_socket, nullptr, nullptr);
        if (client_socket == INVALID_SOCKET) {
            std::cerr << "Accept failed: " << WSAGetLastError() << std::endl;
            continue;
        }
        
        pool.enqueue([client_socket,cached_html] {
            Handle_client(client_socket,cached_html);
        });
        
    }

    closesocket(listen_socket);
    WSACleanup();
    return 0;
}

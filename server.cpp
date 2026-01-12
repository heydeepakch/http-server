#include <iostream>
#include <cstring>
#include <unistd.h>
#include <netinet/in.h>
#include <thread>

void handleClient(int client_fd) {
    char buffer[1024];

    int bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    buffer[bytes] = '\0';

    std::cout << "Received:\n" << buffer << std::endl;

    const char* response = "Hello from threaded C++ server\n";
    send(client_fd, response, strlen(response), 0);

    close(client_fd);
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    bind(server_fd, (sockaddr*)&address, sizeof(address));
    listen(server_fd, 10);

    std::cout << "Server running...\n";

    while (true) {
        int client_fd = accept(server_fd, nullptr, nullptr);
        std::thread t(handleClient, client_fd);
        t.detach();
    }
}

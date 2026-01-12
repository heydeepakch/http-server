#include <iostream>
#include <cstring>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0) {
        perror("socket failed");
        return 1;
    }

    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    perror("setsockopt failed");
    close(server_fd);
    return 1;
    }

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;  // 0.0.0.0
    address.sin_port = htons(8080);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind failed");
        return 1;
    }

    if (listen(server_fd, 10) < 0) {
        perror("listen failed");
        return 1;
    }

    std::cout << "Server listening on port 8080...\n";

    // int client_fd = accept(server_fd, nullptr, nullptr);

    sockaddr_in client_address;
    socklen_t client_len = sizeof(client_address);
    int client_fd = accept(server_fd, (struct sockaddr*)&client_address, &client_len);

    if (client_fd < 0) {
        perror("accept failed");
        return 1;
    }
    std::cout << "Client connected!\n";
    std::cout << "Client IP: " << inet_ntoa(client_address.sin_addr) << "\n";
    std::cout << "Client Port: " << ntohs(client_address.sin_port) << "\n";

    char buffer[1024];
    int bytes = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
    buffer[bytes] = '\0';

    std::cout << "Received:\n" << buffer << std::endl;

    // const char* response = "Hello from C++ server\n";
    // send(client_fd, response, strlen(response), 0);

    send(client_fd, buffer, bytes, 0);
    std::cout << "Echoed back " << bytes << " bytes\n";

    close(client_fd);
    close(server_fd);
    return 0;
}

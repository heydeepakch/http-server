#include <iostream>
#include <cstring>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <unordered_map>
#include <functional>
#include <ctime>

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
};

struct HttpResponse {
    int status;
    std::string body;
    std::string contentType = "text/plain";

    std::string toString() const {
        std::string statusText =
            (status == 200) ? "OK" :
            (status == 404) ? "Not Found" :
            "Internal Server Error";

        return
            "HTTP/1.1 " + std::to_string(status) + " " + statusText + "\r\n"
            "Content-Length: " + std::to_string(body.size()) + "\r\n"
            "Content-Type: " + contentType + "\r\n"
            "Connection: close\r\n"
            "\r\n" +
            body;
    }
};

HttpRequest parseRequest(const std::string& raw) {
    HttpRequest req;
    size_t lineEnd = raw.find("\r\n");
    std::string requestLine = raw.substr(0, lineEnd);

    size_t m1 = requestLine.find(" ");
    size_t m2 = requestLine.find(" ", m1 + 1);

    req.method = requestLine.substr(0, m1);
    req.path = requestLine.substr(m1 + 1, m2 - m1 - 1);
    req.version = requestLine.substr(m2 + 1);

    return req;
}

HttpResponse home(const HttpRequest&) {
    return {200, "Home Page\n"};
}

HttpResponse hello(const HttpRequest&) {
    return {200, "Hello World\n"};
}

HttpResponse timeHandler(const HttpRequest&) {
    time_t now = time(nullptr);
    return {200, ctime(&now)};
}

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    bind(server_fd, (sockaddr*)&addr, sizeof(addr));
    listen(server_fd, 10);

    std::unordered_map<std::string, std::function<HttpResponse(const HttpRequest&)>> router;
    router["/"] = home;
    router["/hello"] = hello;
    router["/time"] = timeHandler;

    fd_set master, readfds;
    FD_ZERO(&master);
    FD_SET(server_fd, &master);

    int maxfd = server_fd;

    std::cout << "HTTP Framework running on 8080...\n";

    while (true) {
        readfds = master;
        select(maxfd + 1, &readfds, nullptr, nullptr, nullptr);

        for (int fd = 0; fd <= maxfd; fd++) {
            if (!FD_ISSET(fd, &readfds)) continue;

            if (fd == server_fd) {
                int client = accept(server_fd, nullptr, nullptr);
                FD_SET(client, &master);
                maxfd = std::max(maxfd, client);
            } else {
                char buf[4096];
                int bytes = recv(fd, buf, sizeof(buf) - 1, 0);

                if (bytes <= 0) {
                    close(fd);
                    FD_CLR(fd, &master);
                    continue;
                }

                buf[bytes] = '\0';
                HttpRequest req = parseRequest(buf);

                HttpResponse res =
                    router.count(req.path)
                        ? router[req.path](req)
                        : HttpResponse{404, "404 Not Found\n"};

                std::string output = res.toString();
                send(fd, output.c_str(), output.size(), 0);

                close(fd);
                FD_CLR(fd, &master);
            }
        }
    }
}
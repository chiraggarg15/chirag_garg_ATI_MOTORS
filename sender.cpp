#include <iostream>
#include <fstream>
#include <cstring>
#include <arpa/inet.h>
#include "utils.h"
#include <unistd.h>

#define PORT 8080
#define CHUNK_SIZE 65536

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server.sin_addr);

    connect(sock, (sockaddr*)&server, sizeof(server));

    std::string filePath = "test.bin";
    std::ifstream file(filePath, std::ios::binary);

    file.seekg(0, std::ios::end);
    size_t fileSize = file.tellg();
    file.seekg(0);

    std::string hash = calculateHash(filePath);

    // Send file size
    send(sock, &fileSize, sizeof(fileSize), 0);

    char buffer[CHUNK_SIZE];
    while (file.read(buffer, sizeof(buffer)) || file.gcount()) {
        send(sock, buffer, file.gcount(), 0);
    }

    // Send hash
    send(sock, hash.c_str(), hash.size(), 0);

    std::cout << "File sent successfully\n";

    close(sock);
}
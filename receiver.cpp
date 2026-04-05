#include <iostream>
#include <fstream>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include "utils.h"

#define PORT 8080
#define CHUNK_SIZE 65536

int main() {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Socket creation failed\n";
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;

    if (bind(server_fd, (sockaddr*)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed\n";
        return 1;
    }

    listen(server_fd, 1);
    std::cout << "Waiting for connection...\n";

    int addrlen = sizeof(address);
    int sock = accept(server_fd, (sockaddr*)&address, (socklen_t*)&addrlen);
    if (sock < 0) {
        std::cerr << "Accept failed\n";
        return 1;
    }

    // Receive file size
    size_t fileSize;
    recv(sock, &fileSize, sizeof(fileSize), 0);
    std::cout << "Receiving file of size: " << fileSize << " bytes\n";

    std::ofstream file("received.bin", std::ios::binary);
    if (!file) {
        std::cerr << "File open failed\n";
        return 1;
    }

    char buffer[CHUNK_SIZE];
    size_t received = 0;

    std::cout << "Receiving file data...\n";

    while (received < fileSize) {
        int bytes = recv(sock, buffer, sizeof(buffer), 0);

        if (bytes <= 0) {
            std::cout << "Connection closed or error\n";
            break;
        }

        file.write(buffer, bytes);
        received += bytes;
    }

    file.close();
    std::cout << "File received: " << received << " bytes\n";

    // Receive hash (handle partial recv)
    char recvHash[65] = {0};
    int total = 0;

    while (total < 64) {
        int bytes = recv(sock, recvHash + total, 64 - total, 0);
        if (bytes <= 0) break;
        total += bytes;
    }

    recvHash[64] = '\0';

    std::cout << "Received Hash: " << recvHash << std::endl;

    // Calculate hash
    std::string calcHash = calculateHash("received.bin");
    std::cout << "Calculated Hash: " << calcHash << std::endl;

    // Compare
    if (calcHash == recvHash) {
        std::cout << "Integrity verified\n";
    } else {
        std::cout << "File corrupted\n";
    }

    close(sock);
    close(server_fd);

    return 0;
}
#include <iostream>
#include <fstream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

#define PORT 8080

void uploadFile(int sock) {
    std::string filename;
    std::cout << "Enter filename to upload: ";
    std::cin >> filename;

    send(sock, "UPLOAD", 10, 0);
    send(sock, filename.c_str(), filename.size() + 1, 0);

    std::ifstream infile(filename, std::ios::binary);
    if (!infile.is_open()) {
        std::cerr << "❌ Could not open file!\n";
        return;
    }

    char buffer[1024];
    while (!infile.eof()) {
        infile.read(buffer, sizeof(buffer));
        send(sock, buffer, infile.gcount(), 0);
    }
    infile.close();
    std::cout << "✅ File uploaded successfully!\n";
}

void downloadFile(int sock) {
    std::string filename;
    std::cout << "Enter filename to download: ";
    std::cin >> filename;

    send(sock, "DOWNLOAD", 10, 0);
    send(sock, filename.c_str(), filename.size() + 1, 0);

    std::ofstream outfile("received_" + filename, std::ios::binary);
    char buffer[1024];
    ssize_t bytes;
    while ((bytes = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        outfile.write(buffer, bytes);
        if (bytes < sizeof(buffer)) break;
    }
    outfile.close();
    std::cout << "✅ File downloaded as: received_" << filename << "\n";
}

void listFiles(int sock) {
    send(sock, "LIST", 10, 0);
    char buffer[2048] = {0};
    recv(sock, buffer, sizeof(buffer), 0);
    std::cout << "\n📁 Files on Server:\n" << buffer << "\n";
}

int main() {
    int sock = 0;
    struct sockaddr_in serv_addr;
    sock = socket(AF_INET, SOCK_STREAM, 0);
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("Connection failed");
        return -1;
    }

    std::cout << "✅ Connected to server!\n";

    // --- LOGIN SECTION ---
    std::string user, pass;
    std::cout << "Username: ";
    std::cin >> user;
    std::cout << "Password: ";
    std::cin >> pass;

    // send username and password separately with null terminator
    send(sock, user.c_str(), user.size() + 1, 0);
    usleep(100000); // delay to prevent merging
    send(sock, pass.c_str(), pass.size() + 1, 0);

    // get server response
    char response[20] = {0};
    recv(sock, response, sizeof(response), 0);

    if (strcmp(response, "AUTH_FAIL") == 0) {
        std::cout << "❌ Authentication failed! Exiting...\n";
        close(sock);
        return 0;
    }

    std::cout << "✅ Login successful!\n";

    // --- MAIN MENU ---
    int choice;
    std::cout << "\n1. Upload a file\n2. Download a file\n3. List all files\nChoose option: ";
    std::cin >> choice;

    if (choice == 1)
        uploadFile(sock);
    else if (choice == 2)
        downloadFile(sock);
    else if (choice == 3)
        listFiles(sock);
    else
        std::cout << "Invalid choice!\n";

    close(sock);
    return 0;
}

#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <dirent.h>

#define PORT 8080

bool authenticateUser(const std::string &username, const std::string &password) {
    std::ifstream file("users.txt");
    if (!file.is_open()) {
        std::cerr << "❌ users.txt file not found!" << std::endl;
        return false;
    }

    std::string line;
    while (getline(file, line)) {
        std::stringstream ss(line);
        std::string user, pass;
        getline(ss, user, ':');
        getline(ss, pass);
        if (user == username && pass == password)
            return true;
    }
    return false;
}

void listFiles(int socket) {
    DIR *dir = opendir(".");
    std::string fileList;
    if (dir) {
        struct dirent *entry;
        while ((entry = readdir(dir)) != NULL) {
            if (entry->d_type == DT_REG) { // regular files only
                fileList += entry->d_name;
                fileList += "\n";
            }
        }
        closedir(dir);
    }
    send(socket, fileList.c_str(), fileList.size(), 0);
}

void sendFile(int socket) {
    char filename[256];
    int n = recv(socket, filename, sizeof(filename), 0);
    filename[n] = '\0';

    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::string msg = "ERROR: File not found!";
        send(socket, msg.c_str(), msg.size(), 0);
        return;
    }

    char buffer[1024];
    while (!file.eof()) {
        file.read(buffer, sizeof(buffer));
        send(socket, buffer, file.gcount(), 0);
    }
    file.close();
    std::cout << "✅ File sent successfully!\n";
}

void receiveFile(int socket) {
    char filename[256];
    int n = recv(socket, filename, sizeof(filename), 0);
    filename[n] = '\0';

    std::ofstream outfile(filename, std::ios::binary);
    char buffer[1024];
    ssize_t bytes;
    while ((bytes = recv(socket, buffer, sizeof(buffer), 0)) > 0) {
        outfile.write(buffer, bytes);
        if (bytes < sizeof(buffer)) break;
    }
    outfile.close();
    std::cout << "✅ File upload complete!\n";
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1, addrlen = sizeof(address);

    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1");
    address.sin_port = htons(PORT);

    bind(server_fd, (struct sockaddr*)&address, sizeof(address));
    listen(server_fd, 3);
    std::cout << "📡 Server listening on 127.0.0.1:" << PORT << "\n";

    new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
    std::cout << "✅ Client connected!\n";

    char user[100] = {0};
    char pass[100] = {0};

    int u = recv(new_socket, user, sizeof(user), 0);
    user[u] = '\0';
    int p = recv(new_socket, pass, sizeof(pass), 0);
    pass[p] = '\0';

    std::cout << "📩 Received username: [" << user << "]\n";
    std::cout << "📩 Received password: [" << pass << "]\n";

    std::string username = user, password = pass;
    bool ok = authenticateUser(username, password);

    if (ok) {
        std::string msg = "AUTH_OK";
        send(new_socket, msg.c_str(), msg.size(), 0);
        std::cout << "✅ User authenticated: " << username << "\n";
    } else {
        std::string msg = "AUTH_FAIL";
        send(new_socket, msg.c_str(), msg.size(), 0);
        std::cout << "❌ Authentication failed for user: " << username << "\n";
        close(new_socket);
        close(server_fd);
        return 0;
    }

    char mode[20];
    int m = recv(new_socket, mode, sizeof(mode), 0);
    mode[m] = '\0';

    if (strcmp(mode, "UPLOAD") == 0)
        receiveFile(new_socket);
    else if (strcmp(mode, "DOWNLOAD") == 0)
        sendFile(new_socket);
    else if (strcmp(mode, "LIST") == 0)
        listFiles(new_socket);
    else
        std::cout << "❌ Unknown command\n";

    close(new_socket);
    close(server_fd);
    return 0;
}

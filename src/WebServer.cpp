#include "WebServer.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <ws2tcpip.h>

using namespace std;

WebServer::WebServer(int listenPort)
    : serverSocket(INVALID_SOCKET), port(listenPort) {}

WebServer::~WebServer() {
    if (serverSocket != INVALID_SOCKET) {
        closesocket(serverSocket);
    }
    WSACleanup();
}

bool WebServer::start() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cerr << "Winsock 初始化失败。" << endl;
        return false;
    }

    serverSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSocket == INVALID_SOCKET) {
        cerr << "创建监听 Socket 失败。" << endl;
        return false;
    }

    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(static_cast<u_short>(port));

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        cerr << "端口 " << port << " 绑定失败，可能已被占用。" << endl;
        closesocket(serverSocket);
        serverSocket = INVALID_SOCKET;
        return false;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cerr << "端口监听失败。" << endl;
        closesocket(serverSocket);
        serverSocket = INVALID_SOCKET;
        return false;
    }

    return true;
}

bool WebServer::acceptRequest(HttpRequest& req) {
    SOCKET client = accept(serverSocket, nullptr, nullptr);
    if (client == INVALID_SOCKET) {
        return false;
    }

    char buffer[4096];
    int received = recv(client, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        closesocket(client);
        return false;
    }
    buffer[received] = '\0';

    istringstream iss(buffer);
    req.method.clear();
    req.path.clear();
    iss >> req.method >> req.path;
    req.clientSocket = client;
    return true;
}

string WebServer::readFileContent(const string& filePath) const {
    ifstream ifs(filePath.c_str(), ios::binary);
    if (!ifs.is_open()) {
        return "";
    }
    ostringstream oss;
    oss << ifs.rdbuf();
    return oss.str();
}

string WebServer::getMimeType(const string& filePath) const {
    if (filePath.size() >= 5 && filePath.substr(filePath.size() - 5) == ".html") {
        return "text/html; charset=utf-8";
    }
    if (filePath.size() >= 4 && filePath.substr(filePath.size() - 4) == ".css") {
        return "text/css; charset=utf-8";
    }
    if (filePath.size() >= 3 && filePath.substr(filePath.size() - 3) == ".js") {
        return "application/javascript; charset=utf-8";
    }
    return "text/plain; charset=utf-8";
}

void WebServer::sendJson(SOCKET clientSocket, const string& jsonBody, int statusCode) {
    string statusText = (statusCode == 200) ? "OK" : "Bad Request";
    ostringstream resp;
    resp << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
         << "Content-Type: application/json; charset=utf-8\r\n"
         << "Content-Length: " << jsonBody.size() << "\r\n"
         << "Cache-Control: no-store\r\n"
         << "Connection: close\r\n\r\n"
         << jsonBody;

    string data = resp.str();
    send(clientSocket, data.c_str(), static_cast<int>(data.size()), 0);
    closesocket(clientSocket);
}

void WebServer::sendStaticFile(SOCKET clientSocket, const string& filePath) {
    string content = readFileContent(filePath);
    if (content.empty()) {
        sendNotFound(clientSocket);
        return;
    }

    ostringstream resp;
    resp << "HTTP/1.1 200 OK\r\n"
         << "Content-Type: " << getMimeType(filePath) << "\r\n"
         << "Content-Length: " << content.size() << "\r\n"
         << "Cache-Control: no-store\r\n"
         << "Connection: close\r\n\r\n"
         << content;

    string data = resp.str();
    send(clientSocket, data.c_str(), static_cast<int>(data.size()), 0);
    closesocket(clientSocket);
}

void WebServer::sendNotFound(SOCKET clientSocket) {
    string body = "404 Not Found";
    ostringstream resp;
    resp << "HTTP/1.1 404 Not Found\r\n"
         << "Content-Type: text/plain; charset=utf-8\r\n"
         << "Content-Length: " << body.size() << "\r\n"
         << "Connection: close\r\n\r\n"
         << body;

    string data = resp.str();
    send(clientSocket, data.c_str(), static_cast<int>(data.size()), 0);
    closesocket(clientSocket);
}

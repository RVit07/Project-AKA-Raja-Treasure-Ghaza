#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <cctype>

void sendAll(SOCKET sock, const std::string& data) {
    size_t totalSent = 0;
    while (totalSent < data.size()) {
        int sent = send(sock, data.data() + totalSent, static_cast<int>(data.size() - totalSent), 0);
        if (sent <= 0) break;
        totalSent += sent;
    }
}

std::string buildHttpResponse(int statusCode, const std::string& statusText, const std::string& contentType, const std::string& body) {
    std::ostringstream res;
    res << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Connection: close\r\n\r\n"
        << body;
    return res.str();
}

std::string extractJsonString(const std::string& json, const std::string& key) {
    std::string pattern = "\"" + key + "\"";
    size_t keyPos = json.find(pattern);
    if (keyPos == std::string::npos) return "";
    size_t colonPos = json.find(':', keyPos + pattern.size());
    if (colonPos == std::string::npos) return "";
    size_t startQuote = json.find('"', colonPos + 1);
    if (startQuote == std::string::npos) return "";
    size_t endQuote = json.find('"', startQuote + 1);
    if (endQuote == std::string::npos) return "";
    return json.substr(startQuote + 1, endQuote - startQuote - 1);
}

std::string sanitizeArg(const std::string& input, const std::string& fallback) {
    std::string clean;
    for (unsigned char c : input) {
        if (std::isalnum(c) || c == '_' || c == ',') {
            clean += static_cast<char>(c);
        }
    }
    return clean.empty() ? fallback : clean;
}

int main() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "Gagal inisialisasi Winsock.\n";
        return 1;
    }

    SOCKET serverSock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (serverSock == INVALID_SOCKET) {
        std::cerr << "Gagal membuat socket.\n";
        WSACleanup();
        return 1;
    }

    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(3000);

    if (bind(serverSock, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR) {
        std::cerr << "Port 3000 sedang digunakan.\n";
        closesocket(serverSock);
        WSACleanup();
        return 1;
    }

    listen(serverSock, SOMAXCONN);
    std::cout << "Server C++ berjalan di http://localhost:3000\n";
    std::cout << "Tekan Ctrl + C di terminal untuk menghentikan server.\n";

    while (true) {
        SOCKET clientSock = accept(serverSock, nullptr, nullptr);
        if (clientSock == INVALID_SOCKET) continue;

        std::string rawRequest;
        char buffer[4096];
        size_t headerEnd = std::string::npos;

        while ((headerEnd = rawRequest.find("\r\n\r\n")) == std::string::npos) {
            int bytes = recv(clientSock, buffer, sizeof(buffer), 0);
            if (bytes <= 0) break;
            rawRequest.append(buffer, bytes);
        }

        if (headerEnd != std::string::npos) {
            size_t contentLength = 0;
            std::string headersLower = rawRequest.substr(0, headerEnd);
            for (char& c : headersLower) {
                c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            }

            size_t clPos = headersLower.find("content-length:");
            if (clPos != std::string::npos) {
                size_t valStart = clPos + 15;
                size_t valEnd = headersLower.find("\r\n", valStart);
                try {
                    contentLength = std::stoul(headersLower.substr(valStart, valEnd - valStart));
                } catch (...) {
                    contentLength = 0;
                }
            }

            size_t bodyStart = headerEnd + 4;
            while (rawRequest.size() < bodyStart + contentLength) {
                int bytes = recv(clientSock, buffer, sizeof(buffer), 0);
                if (bytes <= 0) break;
                rawRequest.append(buffer, bytes);
            }

            std::string firstLine = rawRequest.substr(0, rawRequest.find("\r\n"));
            std::string body = (rawRequest.size() >= bodyStart) ? rawRequest.substr(bodyStart) : "";

            if (firstLine.rfind("GET / ", 0) == 0) {
                std::ifstream htmlFile("index.html", std::ios::binary);
                if (htmlFile.is_open()) {
                    std::ostringstream ss;
                    ss << htmlFile.rdbuf();
                    sendAll(clientSock, buildHttpResponse(200, "OK", "text/html; charset=utf-8", ss.str()));
                } else {
                    sendAll(clientSock, buildHttpResponse(404, "Not Found", "text/plain", "index.html tidak ditemukan"));
                }
            } else if (firstLine.rfind("POST /api/benchmark ", 0) == 0) {
                std::string mode = sanitizeArg(extractJsonString(body, "mode"), "both");
                std::string sortBy = sanitizeArg(extractJsonString(body, "sortBy"), "price");
                std::string order = sanitizeArg(extractJsonString(body, "order"), "asc");
                std::string condition = sanitizeArg(extractJsonString(body, "condition"), "random");
                std::string sizes = sanitizeArg(extractJsonString(body, "sizes"), "10,100,500,1000,2500,5000,10000");

                std::string cmd = "quicksort_engine.exe " + mode + " " + sortBy + " " + order + " " + condition + " " + sizes;
                FILE* pipe = _popen(cmd.c_str(), "r");

                if (!pipe) {
                    sendAll(clientSock, buildHttpResponse(500, "Internal Server Error", "application/json",
                        "{\"error\":\"Gagal menjalankan quicksort_engine.exe\"}"));
                } else {
                    std::string jsonOut;
                    char outBuf[4096];
                    while (fgets(outBuf, sizeof(outBuf), pipe) != nullptr) {
                        jsonOut += outBuf;
                    }
                    _pclose(pipe);
                    sendAll(clientSock, buildHttpResponse(200, "OK", "application/json", jsonOut));
                }
            } else {
                sendAll(clientSock, buildHttpResponse(404, "Not Found", "text/plain", "Not Found"));
            }
        }

        closesocket(clientSock);
    }

    closesocket(serverSock);
    WSACleanup();
    return 0;
}
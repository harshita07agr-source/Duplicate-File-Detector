#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

#include <winsock2.h>
#include <ws2tcpip.h>

#include "file.h"
#include "filescanner.h"
#include "sizefilter.h"
#include "hasher.h"
#include "duplicatehashmap.h"
#include "storageoptimizer.h"

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string jsonEscape(const string &value)
{
    string result;

    for (size_t i = 0; i < value.size(); i++)
    {
        char c = value[i];

        if (c == '"')
            result += "\\\"";
        else if (c == '\\')
            result += "\\\\";
        else if (c == '\n')
            result += "\\n";
        else if (c == '\r')
            result += "\\r";
        else if (c == '\t')
            result += "\\t";
        else if ((unsigned char)c < 32)
            result += ' ';
        else
            result += c;
    }

    return result;
}

string jsonUnescape(const string &value)
{
    string result;

    for (size_t i = 0; i < value.size(); i++)
    {
        if (value[i] == '\\' && i + 1 < value.size())
        {
            i++;

            if (value[i] == 'n')
                result += '\n';
            else if (value[i] == 'r')
                result += '\r';
            else if (value[i] == 't')
                result += '\t';
            else
                result += value[i];
        }
        else
        {
            result += value[i];
        }
    }

    return result;
}

string extractDirectoryPath(const string &body)
{
    string key = "\"directoryPath\"";

    size_t position = body.find(key);

    if (position == string::npos)
        return "";

    position = body.find(':', position);

    if (position == string::npos)
        return "";

    position = body.find('"', position);

    if (position == string::npos)
        return "";

    size_t end = position + 1;

    bool escaped = false;

    while (end < body.size())
    {
        if (body[end] == '"' && !escaped)
            break;

        if (body[end] == '\\' && !escaped)
            escaped = true;
        else
            escaped = false;

        end++;
    }

    if (end >= body.size())
        return "";

    return jsonUnescape(
        body.substr(position + 1, end - position - 1));
}

string errorResponse(const string &message)
{
    return "{\"error\":\"" + jsonEscape(message) + "\"}";
}

string scanDirectory(const string &directoryPath)
{
    FileScanner scanner;

    vector<File> files = scanner.scanDirectory(directoryPath);

    if (files.empty())
    {
        return "{"
               "\"filesScanned\":0,"
               "\"candidateFiles\":0,"
               "\"verifiedCandidates\":0,"
               "\"duplicateGroupCount\":0,"
               "\"duplicateFileCount\":0,"
               "\"recoverableStorage\":0,"
               "\"groups\":[]"
               "}";
    }

    SizeFilter sizeFilter;

    vector<vector<File>> sizeGroups =
        sizeFilter.groupBySize(files);

    vector<File> candidates =
        sizeFilter.getCandidateFiles(sizeGroups);

    Hasher hasher;

    vector<pair<string, File>> preliminaryGroups;

    for (File &file : candidates)
    {
        string firstHash = hasher.firstKBHash(file);

        if (!firstHash.empty())
        {
            preliminaryGroups.push_back(
                make_pair(firstHash, file));
        }
    }

    sort(
        preliminaryGroups.begin(),
        preliminaryGroups.end(),
        [](const pair<string, File> &a,
           const pair<string, File> &b)
        {
            return a.first < b.first;
        });

    vector<File> verifiedCandidates;

    size_t i = 0;

    while (i < preliminaryGroups.size())
    {
        size_t j = i + 1;

        while (
            j < preliminaryGroups.size() &&
            preliminaryGroups[j].first ==
                preliminaryGroups[i].first)
        {
            j++;
        }

        // Perform full SHA-256 hashing only when
        // multiple files have the same first-KB hash.
        if (j - i > 1)
        {
            for (size_t k = i; k < j; k++)
            {
                File file = preliminaryGroups[k].second;

                file.signature = hasher.sha256Hash(file);

                if (!file.signature.empty())
                {
                    verifiedCandidates.push_back(file);
                }
            }
        }

        i = j;
    }

    DuplicateHashMap duplicateHashMap;

    duplicateHashMap.buildMap(verifiedCandidates);

    vector<vector<File>> duplicateGroups =
        duplicateHashMap.getDuplicateGroups();

    StorageOptimizer optimizer;

    long long recoverableStorage = 0;

    for (size_t g = 0; g < duplicateGroups.size(); g++)
    {
        recoverableStorage +=
            optimizer.calculateRecoverableStorage(
                duplicateGroups[g]);
    }

    stringstream json;

    json << "{";

    json << "\"filesScanned\":" << files.size() << ",";
    json << "\"candidateFiles\":" << candidates.size() << ",";
    json << "\"verifiedCandidates\":" << verifiedCandidates.size() << ",";

    json << "\"duplicateGroupCount\":"
         << duplicateHashMap.getDuplicateGroupCount() << ",";

    json << "\"duplicateFileCount\":"
         << duplicateHashMap.getDuplicateFileCount() << ",";

    json << "\"recoverableStorage\":"
         << recoverableStorage << ",";

    json << "\"groups\":[";

    for (size_t g = 0; g < duplicateGroups.size(); g++)
    {
        if (g > 0)
            json << ",";

        json << "{";

        // Use the existing StorageOptimizer recommendation.
        File recommendedFile =
            optimizer.chooseFileToKeep(duplicateGroups[g]);

        json << "\"recommendedFile\":{";
        json << "\"name\":\""
             << jsonEscape(recommendedFile.name) << "\",";
        json << "\"path\":\""
             << jsonEscape(recommendedFile.path) << "\",";
        json << "\"size\":" << recommendedFile.size;
        json << "},";

        json << "\"files\":[";

        for (size_t f = 0; f < duplicateGroups[g].size(); f++)
        {
            if (f > 0)
                json << ",";

            File &file = duplicateGroups[g][f];

            json << "{";

            json << "\"name\":\""
                 << jsonEscape(file.name) << "\",";

            json << "\"path\":\""
                 << jsonEscape(file.path) << "\",";

            json << "\"extension\":\""
                 << jsonEscape(file.extension) << "\",";

            json << "\"size\":" << file.size;

            json << "}";
        }

        json << "]";
        json << "}";
    }

    json << "]";

    json << "}";

    return json.str();
}

string getMimeType(const string &path)
{
    if (path.find(".html") != string::npos)
        return "text/html";

    if (path.find(".css") != string::npos)
        return "text/css";

    if (path.find(".js") != string::npos)
        return "application/javascript";

    return "text/plain";
}

string readFrontendFile(const string &fileName)
{
    string path = "frontend/" + fileName;

    if (fileName != "index.html" &&
        fileName != "style.css" &&
        fileName != "script.js")
    {
        return "";
    }

    ifstream file(path.c_str(), ios::binary);

    if (!file)
        return "";

    stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

void sendResponse(
    SOCKET client,
    const string &status,
    const string &contentType,
    const string &body)
{
    string response =
        "HTTP/1.1 " + status + "\r\n"
                               "Content-Type: " +
        contentType + "; charset=utf-8\r\n"
                      "Content-Length: " +
        to_string(body.size()) + "\r\n"
                                 "Access-Control-Allow-Origin: http://127.0.0.1:8080\r\n"
                                 "Connection: close\r\n"
                                 "\r\n" +
        body;

    send(
        client,
        response.c_str(),
        (int)response.size(),
        0);
}

void handleClient(SOCKET client)
{
    string request;
    char buffer[4096];

    size_t headerEnd = string::npos;
    size_t contentLength = 0;

    while (true)
    {
        int received = recv(
            client,
            buffer,
            sizeof(buffer),
            0);

        if (received <= 0)
            break;

        request.append(buffer, received);

        if (headerEnd == string::npos)
        {
            headerEnd = request.find("\r\n\r\n");

            if (headerEnd != string::npos)
            {
                string headers =
                    request.substr(0, headerEnd);

                size_t lengthPosition =
                    headers.find("Content-Length:");

                if (lengthPosition != string::npos)
                {
                    lengthPosition += 15;

                    while (lengthPosition < headers.size() &&
                           headers[lengthPosition] == ' ')
                    {
                        lengthPosition++;
                    }

                    contentLength =
                        (size_t)atoi(
                            headers.c_str() + lengthPosition);
                }
            }
        }

        if (headerEnd != string::npos &&
            request.size() >= headerEnd + 4 + contentLength)
        {
            break;
        }

        if (request.size() > 1024 * 1024)
            break;
    }

    if (headerEnd == string::npos)
    {
        sendResponse(
            client,
            "400 Bad Request",
            "application/json",
            errorResponse("Invalid HTTP request."));

        closesocket(client);
        return;
    }

    string headers = request.substr(0, headerEnd);

    string body = request.substr(headerEnd + 4);

    stringstream requestLine(headers);

    string method;
    string route;

    requestLine >> method >> route;

    if (method == "OPTIONS")
    {
        sendResponse(
            client,
            "204 No Content",
            "text/plain",
            "");

        closesocket(client);
        return;
    }

    if (method == "GET")
    {
        string fileName;

        if (route == "/" || route == "/index.html")
            fileName = "index.html";
        else if (route == "/style.css")
            fileName = "style.css";
        else if (route == "/script.js")
            fileName = "script.js";

        if (fileName.empty())
        {
            sendResponse(
                client,
                "404 Not Found",
                "text/plain",
                "Page not found.");
        }
        else
        {
            string content = readFrontendFile(fileName);

            if (content.empty())
            {
                sendResponse(
                    client,
                    "500 Internal Server Error",
                    "text/plain",
                    "Could not load frontend files.");
            }
            else
            {
                sendResponse(
                    client,
                    "200 OK",
                    getMimeType(fileName),
                    content);
            }
        }
    }
    else if (method == "POST" && route == "/scan")
    {
        string directoryPath =
            extractDirectoryPath(body);

        if (directoryPath.empty())
        {
            sendResponse(
                client,
                "400 Bad Request",
                "application/json",
                errorResponse("Directory path is missing."));
        }
        else
        {
            cout << "Scanning: "
                 << directoryPath << endl;

            string result =
                scanDirectory(directoryPath);

            sendResponse(
                client,
                "200 OK",
                "application/json",
                result);
        }
    }
    else
    {
        sendResponse(
            client,
            "404 Not Found",
            "application/json",
            errorResponse("Route not found."));
    }

    closesocket(client);
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "Winsock initialization failed." << endl;
        return 1;
    }

    SOCKET serverSocket =
        socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Could not create server socket." << endl;
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress;

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(8080);
    serverAddress.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    if (bind(
            serverSocket,
            (sockaddr *)&serverAddress,
            sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Could not bind to port 8080." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, 5) == SOCKET_ERROR)
    {
        cout << "Could not start listening." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "====================================" << endl;
    cout << "  DUPLICATE FILE DETECTOR WEB SERVER" << endl;
    cout << "====================================" << endl;
    cout << "Open: http://127.0.0.1:8080" << endl;
    cout << "Press Ctrl+C to stop the server." << endl;

    while (true)
    {
        SOCKET client = accept(
            serverSocket,
            NULL,
            NULL);

        if (client == INVALID_SOCKET)
            continue;

        handleClient(client);
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
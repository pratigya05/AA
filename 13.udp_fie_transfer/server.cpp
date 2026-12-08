/*
EXPERIMENT 13:
UDP File Transfer

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.

WIRESHARK:
1. Open Wireshark on Computer 1 or Computer 2.
2. Select the active Wi-Fi or Ethernet network interface.
3. Start packet capture.
4. Run the server and client.
5. Transfer the files.
6. Apply this display filter:
udp.port == 5001
*/
server.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001
#define MAX_PAYLOAD 1000
#define HEADER_SIZE 11
#define MAX_RETRIES 10

const unsigned char REQUEST = 1;
const unsigned char FILE_INFO = 2;
const unsigned char FILE_DATA = 3;
const unsigned char ACK = 4;
const unsigned char ERROR_MSG = 5;

const int TIMEOUT_MS = 1000;

// Create and send a UDP packet
bool sendPacket(SOCKET sock, const sockaddr_in& address,
                unsigned char type, uint32_t sequence,
                const char* data, uint16_t length)
{
    char packet[HEADER_SIZE + MAX_PAYLOAD];

    if (length > MAX_PAYLOAD)
        return false;

    memcpy(packet, "UFT1", 4);
    packet[4] = type;

    uint32_t netSequence = htonl(sequence);
    uint16_t netLength = htons(length);

    memcpy(packet + 5, &netSequence, 4);
    memcpy(packet + 9, &netLength, 2);

    if (length > 0)
        memcpy(packet + HEADER_SIZE, data, length);

    int result = sendto(
        sock, packet, HEADER_SIZE + length, 0,
        (const sockaddr*)&address, sizeof(address)
    );

    return result == HEADER_SIZE + length;
}

// Receive and decode a UDP packet
bool receivePacket(SOCKET sock, char* buffer, int bufferSize,
                   int& received, sockaddr_in& from,
                   unsigned char& type, uint32_t& sequence,
                   uint16_t& length)
{
    int fromSize = sizeof(from);

    received = recvfrom(
        sock, buffer, bufferSize, 0,
        (sockaddr*)&from, &fromSize
    );

    if (received == SOCKET_ERROR || received < HEADER_SIZE)
        return false;

    if (memcmp(buffer, "UFT1", 4) != 0)
        return false;

    uint32_t netSequence;
    uint16_t netLength;

    type = (unsigned char)buffer[4];

    memcpy(&netSequence, buffer + 5, 4);
    memcpy(&netLength, buffer + 9, 2);

    sequence = ntohl(netSequence);
    length = ntohs(netLength);

    if (length > MAX_PAYLOAD ||
        received != HEADER_SIZE + length)
        return false;

    return true;
}

// Check whether a packet came from the expected client
bool sameAddress(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_family == b.sin_family &&
           a.sin_port == b.sin_port &&
           a.sin_addr.s_addr == b.sin_addr.s_addr;
}

// Validate the requested file name
bool validFileName(const string& name)
{
    return !name.empty() &&
           name.find("..") == string::npos &&
           name.find('/') == string::npos &&
           name.find('\\') == string::npos;
}

// Send a packet and wait for its acknowledgement
bool sendWithAck(SOCKET sock, const sockaddr_in& client,
                 char* packet, int packetSize,
                 uint32_t expectedSequence)
{
    char buffer[HEADER_SIZE + MAX_PAYLOAD];

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++)
    {
        int sent = sendto(
            sock, packet, packetSize, 0,
            (const sockaddr*)&client, sizeof(client)
        );

        if (sent != packetSize)
            continue;

        cout << "Sent packet " << expectedSequence
             << ", attempt " << attempt << "\n";

        int received;
        unsigned char type;
        uint32_t sequence;
        uint16_t length;
        sockaddr_in from{};

        if (receivePacket(sock, buffer, sizeof(buffer),
                          received, from, type, sequence, length))
        {
            if (sameAddress(from, client) &&
                type == ACK &&
                sequence == expectedSequence &&
                length == 0)
            {
                cout << "ACK received for packet "
                     << expectedSequence << "\n";
                return true;
            }
        }
    }

    return false;
}

// Build a packet before sending it with ACK
bool sendReliable(SOCKET sock, const sockaddr_in& client,
                  unsigned char type, uint32_t sequence,
                  const char* data, uint16_t length)
{
    char packet[HEADER_SIZE + MAX_PAYLOAD];

    if (length > MAX_PAYLOAD)
        return false;

    memcpy(packet, "UFT1", 4);
    packet[4] = type;

    uint32_t netSequence = htonl(sequence);
    uint16_t netLength = htons(length);

    memcpy(packet + 5, &netSequence, 4);
    memcpy(packet + 9, &netLength, 2);

    if (length > 0)
        memcpy(packet + HEADER_SIZE, data, length);

    return sendWithAck(
        sock, client, packet, HEADER_SIZE + length, sequence
    );
}

// Convert file size into 8 bytes
void encodeSize(uint64_t size, char buffer[8])
{
    for (int i = 0; i < 8; i++)
        buffer[i] = (char)(size >> (56 - i * 8));
}

// Handle one file request
void transferFile(SOCKET sock, const sockaddr_in& client,
                  const string& category, const string& fileName)
{
    if (!validFileName(fileName))
    {
        string error = "Invalid file name.";
        sendPacket(sock, client, ERROR_MSG, 0,
                   error.c_str(), (uint16_t)error.size());
        return;
    }

    ifstream file(fileName, ios::binary);

    if (!file)
    {
        string error = "File not found on server.";
        sendPacket(sock, client, ERROR_MSG, 0,
                   error.c_str(), (uint16_t)error.size());

        cout << "File not found: " << fileName << "\n";
        return;
    }

    file.seekg(0, ios::end);
    streamoff position = file.tellg();

    if (position < 0)
    {
        string error = "Unable to determine file size.";
        sendPacket(sock, client, ERROR_MSG, 0,
                   error.c_str(), (uint16_t)error.size());
        return;
    }

    uint64_t fileSize = (uint64_t)position;
    file.seekg(0, ios::beg);

    cout << "\nCategory: " << category << "\n";
    cout << "Requested file: " << fileName << "\n";
    cout << "File size: " << fileSize << " bytes\n";

    // Send file information
    char sizeBuffer[8];
    encodeSize(fileSize, sizeBuffer);

    if (!sendReliable(sock, client, FILE_INFO, 0,
                      sizeBuffer, 8))
    {
        cout << "File information acknowledgement failed.\n";
        return;
    }

    // Send file data in chunks
    char data[MAX_PAYLOAD];
    uint32_t sequence = 1;
    uint64_t totalSent = 0;

    cout << "Sending file data...\n";

    while (totalSent < fileSize)
    {
        uint64_t remaining = fileSize - totalSent;

        int bytesToRead = (remaining < MAX_PAYLOAD)
            ? (int)remaining : MAX_PAYLOAD;

        file.read(data, bytesToRead);
        int bytesRead = (int)file.gcount();

        if (bytesRead != bytesToRead)
        {
            cout << "File read error.\n";
            return;
        }

        if (!sendReliable(sock, client, FILE_DATA,
                          sequence, data, (uint16_t)bytesRead))
        {
            cout << "Transfer failed at packet "
                 << sequence << "\n";
            return;
        }

        totalSent += bytesRead;
        sequence++;
    }

    file.close();

    cout << "File transfer completed successfully.\n";
    cout << "Total bytes sent: " << totalSent << "\n";
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    SOCKET serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR)
    {
        cout << "Bind failed. Port may already be in use.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout
    DWORD timeout = TIMEOUT_MS;

    setsockopt(serverSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    cout << "UDP FILE SERVER STARTED\n";
    cout << "Port: " << PORT << "\n";
    cout << "Waiting for client requests...\n";

    char packet[HEADER_SIZE + MAX_PAYLOAD];

    while (true)
    {
        int received;
        unsigned char type;
        uint32_t sequence;
        uint16_t length;
        sockaddr_in clientAddress{};

        if (!receivePacket(serverSocket, packet, sizeof(packet),
                           received, clientAddress, type,
                           sequence, length))
            continue;

        if (type != REQUEST)
            continue;

        string request(packet + HEADER_SIZE, length);

        size_t separator = request.find('|');

        if (separator == string::npos)
            continue;

        string category = request.substr(0, separator);
        string fileName = request.substr(separator + 1);

        if (category != "SCRIPT" &&
            category != "TEXT" &&
            category != "AUDIO" &&
            category != "VIDEO")
        {
            string error = "Invalid file category.";
            sendPacket(serverSocket, clientAddress, ERROR_MSG, 0,
                       error.c_str(), (uint16_t)error.size());
            continue;
        }

        cout << "\nClient connected from: "
             << inet_ntoa(clientAddress.sin_addr) << "\n";

        transferFile(serverSocket, clientAddress,
                     category, fileName);

        cout << "Waiting for next request...\n";
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}

*/
client.cpp
/*

#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

#define PORT 5001
#define MAX_PAYLOAD 1000
#define HEADER_SIZE 11
#define MAX_RETRIES 15

// Change this to the server computer's IP address
#define SERVER_IP "192.168.1.6"

const unsigned char REQUEST = 1;
const unsigned char FILE_INFO = 2;
const unsigned char FILE_DATA = 3;
const unsigned char ACK = 4;
const unsigned char ERROR_MSG = 5;

const int TIMEOUT_MS = 1000;

// Create and send a UDP packet
bool sendPacket(SOCKET sock, const sockaddr_in& address,
                unsigned char type, uint32_t sequence,
                const char* data, uint16_t length)
{
    char packet[HEADER_SIZE + MAX_PAYLOAD];

    if (length > MAX_PAYLOAD)
        return false;

    memcpy(packet, "UFT1", 4);
    packet[4] = type;

    uint32_t netSequence = htonl(sequence);
    uint16_t netLength = htons(length);

    memcpy(packet + 5, &netSequence, 4);
    memcpy(packet + 9, &netLength, 2);

    if (length > 0)
        memcpy(packet + HEADER_SIZE, data, length);

    int result = sendto(
        sock, packet, HEADER_SIZE + length, 0,
        (const sockaddr*)&address, sizeof(address)
    );

    return result == HEADER_SIZE + length;
}

// Receive and decode a UDP packet
bool receivePacket(SOCKET sock, char* buffer, int bufferSize,
                   int& received, sockaddr_in& from,
                   unsigned char& type, uint32_t& sequence,
                   uint16_t& length)
{
    int fromSize = sizeof(from);

    received = recvfrom(
        sock, buffer, bufferSize, 0,
        (sockaddr*)&from, &fromSize
    );

    if (received == SOCKET_ERROR || received < HEADER_SIZE)
        return false;

    if (memcmp(buffer, "UFT1", 4) != 0)
        return false;

    uint32_t netSequence;
    uint16_t netLength;

    type = (unsigned char)buffer[4];

    memcpy(&netSequence, buffer + 5, 4);
    memcpy(&netLength, buffer + 9, 2);

    sequence = ntohl(netSequence);
    length = ntohs(netLength);

    if (length > MAX_PAYLOAD ||
        received != HEADER_SIZE + length)
        return false;

    return true;
}

// Check sender address
bool sameAddress(const sockaddr_in& a, const sockaddr_in& b)
{
    return a.sin_family == b.sin_family &&
           a.sin_port == b.sin_port &&
           a.sin_addr.s_addr == b.sin_addr.s_addr;
}

// Convert 8 bytes into file size
uint64_t decodeSize(const char buffer[8])
{
    uint64_t size = 0;

    for (int i = 0; i < 8; i++)
    {
        size = (size << 8) |
               (unsigned char)buffer[i];
    }

    return size;
}

// Validate filename
bool validFileName(const string& name)
{
    return !name.empty() &&
           name.find("..") == string::npos &&
           name.find('/') == string::npos &&
           name.find('\\') == string::npos;
}

// Transfer one requested file
void receiveFile(SOCKET sock, const sockaddr_in& serverAddress,
                 const string& category, const string& fileName)
{
    string request = category + "|" + fileName;

    if (request.size() > MAX_PAYLOAD)
    {
        cout << "Request is too long.\n";
        return;
    }

    char packet[HEADER_SIZE + MAX_PAYLOAD];

    int received;
    unsigned char type;
    uint32_t sequence;
    uint16_t length;
    sockaddr_in fromAddress{};

    bool gotInfo = false;
    uint64_t fileSize = 0;

    cout << "\nSending file request...\n";

    // Request file and wait for file information
    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++)
    {
        sendPacket(sock, serverAddress, REQUEST, 0,
                   request.c_str(), (uint16_t)request.size());

        if (!receivePacket(sock, packet, sizeof(packet),
                           received, fromAddress, type,
                           sequence, length))
            continue;

        if (!sameAddress(fromAddress, serverAddress))
            continue;

        if (type == ERROR_MSG)
        {
            cout << "Server: "
                 << string(packet + HEADER_SIZE, length) << "\n";
            return;
        }

        if (type == FILE_INFO && sequence == 0 && length == 8)
        {
            fileSize = decodeSize(packet + HEADER_SIZE);

            // Acknowledge file information
            sendPacket(sock, serverAddress, ACK, 0, nullptr, 0);

            gotInfo = true;
            break;
        }
    }

    if (!gotInfo)
    {
        cout << "No file information received from server.\n";
        return;
    }

    cout << "File size: " << fileSize << " bytes\n";

    string outputName = "received_" + fileName;

    ofstream outputFile(outputName, ios::binary | ios::trunc);

    if (!outputFile)
    {
        cout << "Could not create output file.\n";
        return;
    }

    cout << "Receiving file...\n";

    uint64_t totalReceived = 0;
    uint32_t expectedSequence = 1;
    int timeoutCount = 0;
    bool transferOK = true;

    // Receive file chunks
    while (totalReceived < fileSize)
    {
        if (!receivePacket(sock, packet, sizeof(packet),
                           received, fromAddress, type,
                           sequence, length))
        {
            timeoutCount++;

            if (timeoutCount >= MAX_RETRIES)
            {
                cout << "Timeout. Transfer failed.\n";
                transferOK = false;
                break;
            }

            continue;
        }

        if (!sameAddress(fromAddress, serverAddress))
            continue;

        if (type != FILE_DATA)
            continue;

        // Duplicate packet: send ACK again
        if (sequence < expectedSequence)
        {
            cout << "Duplicate packet received: "
                 << sequence << "\n";

            sendPacket(sock, serverAddress, ACK,
                       sequence, nullptr, 0);
            continue;
        }

        // Ignore packets received out of order
        if (sequence > expectedSequence)
        {
            cout << "Out-of-order packet received.\n";
            continue;
        }

        uint64_t remaining = fileSize - totalReceived;

        uint16_t expectedLength =
            (remaining < MAX_PAYLOAD)
            ? (uint16_t)remaining : MAX_PAYLOAD;

        if (length != expectedLength)
        {
            cout << "Invalid packet size.\n";
            continue;
        }

        // Write received data into file
        outputFile.write(packet + HEADER_SIZE, length);

        if (!outputFile)
        {
            cout << "File writing failed.\n";
            transferOK = false;
            break;
        }

        // Send acknowledgement
        if (!sendPacket(sock, serverAddress, ACK,
                        sequence, nullptr, 0))
        {
            cout << "ACK sending failed.\n";
            transferOK = false;
            break;
        }

        totalReceived += length;
        expectedSequence++;
        timeoutCount = 0;

        cout << "Received packet " << sequence
             << " (" << length << " bytes)\n";
    }

    outputFile.close();

    if (transferOK && totalReceived == fileSize)
    {
        cout << "\nFile transferred successfully!\n";
        cout << "Saved as: " << outputName << "\n";
        cout << "Total bytes received: "
             << totalReceived << "\n";
    }
    else
    {
        cout << "\nFile transfer incomplete.\n";
    }
}

int main()
{
    WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
    {
        cout << "WSAStartup failed.\n";
        return 1;
    }

    // Create UDP socket
    SOCKET clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET)
    {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);

    if (inet_pton(AF_INET, SERVER_IP,
                  &serverAddress.sin_addr) != 1)
    {
        cout << "Invalid server IP address.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout
    DWORD timeout = TIMEOUT_MS;

    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
               (const char*)&timeout, sizeof(timeout));

    cout << "UDP FILE CLIENT STARTED\n";
    cout << "Server IP: " << SERVER_IP << "\n";
    cout << "Server Port: " << PORT << "\n";

    while (true)
    {
        cout << "\n===== FILE TRANSFER MENU =====\n";
        cout << "1. Script File\n";
        cout << "2. Text File\n";
        cout << "3. Audio File\n";
        cout << "4. Video File\n";
        cout << "5. Exit\n";
        cout << "Enter your choice: ";

        string choice;
        getline(cin, choice);

        if (choice == "5")
            break;

        string category;

        if (choice == "1")
            category = "SCRIPT";
        else if (choice == "2")
            category = "TEXT";
        else if (choice == "3")
            category = "AUDIO";
        else if (choice == "4")
            category = "VIDEO";
        else
        {
            cout << "Invalid choice.\n";
            continue;
        }

        string fileName;

        cout << "Enter filename: ";
        getline(cin, fileName);

        if (!validFileName(fileName))
        {
            cout << "Invalid filename.\n";
            continue;
        }

        receiveFile(clientSocket, serverAddress,
                    category, fileName);
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "Client closed.\n";

    return 0;
}
*/

/*
EXPERIMENT 3:
Error Detection and Correction using Hamming Code
8-bit ASCII using TCP Client-Server Communication

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start the server before running the client.
Server listens on TCP port 8080.

WIRESHARK:
1. Open Wireshark.
2. Select Npcap Loopback Adapter.
3. Start packet capture.
4. Apply filter: tcp.port == 8080
5. Run server first, then client.
*/
server.cpp
/*
#include <iostream>
#include <string>
#include <winsock2.h>

using namespace std;

// Check whether a position is a power of 2
bool isPowerOfTwo(int n) {
    return n > 0 && (n & (n - 1)) == 0;
}

// Send all bytes, handling partial TCP sends
bool sendAll(SOCKET s, const string& data) {

    int total = 0;

    while (total < (int)data.size()) {

        int sent = send(s, data.c_str() + total,
                        (int)data.size() - total, 0);

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        total += sent;
    }

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET serverSocket, clientSocket;

    sockaddr_in server = {};
    sockaddr_in client = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!";
        return 1;
    }

    // Create TCP socket
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {

        cout << "Socket creation failed!";

        WSACleanup();
        return 1;
    }

    // Server configuration
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(8080);

    // Bind socket to port 8080
    if (bind(serverSocket, (sockaddr*)&server,
             sizeof(server)) == SOCKET_ERROR) {

        cout << "Binding failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Listen for client connection
    if (listen(serverSocket, 1) == SOCKET_ERROR) {

        cout << "Listen failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Hamming Code Server Started..." << endl;
    cout << "Waiting for client connection..." << endl;

    int clientSize = sizeof(client);

    // Accept client connection
    clientSocket = accept(serverSocket,
                          (sockaddr*)&client,
                          &clientSize);

    if (clientSocket == INVALID_SOCKET) {

        cout << "Client connection failed!";

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nClient connected successfully!" << endl;

    // Receive complete codeword until newline
    string receivedCodeword;
    char ch;

    while (true) {

        int bytes = recv(clientSocket, &ch, 1, 0);

        if (bytes <= 0 || ch == '\n')
            break;

        receivedCodeword += ch;

        if (receivedCodeword.length() > 12)
            break;
    }

    cout << "\nReceived Hamming Code: "
         << receivedCodeword << endl;

    // Validate codeword length
    if (receivedCodeword.length() != 12) {

        cout << "Invalid codeword length!" << endl;

        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Validate binary data
    for (char bit : receivedCodeword) {

        if (bit != '0' && bit != '1') {

            cout << "Invalid binary codeword!" << endl;

            closesocket(clientSocket);
            closesocket(serverSocket);
            WSACleanup();
            return 1;
        }
    }

    int n = receivedCodeword.length();

    // Store received bits
    int received[13] = {0};

    for (int i = 1; i <= n; i++) {
        received[i] = receivedCodeword[n - i] - '0';
    }

    // Calculate syndrome to detect error
    int errorPosition = 0;

    for (int p = 0; p < 4; p++) {

        int parityPosition = 1 << p;
        int parity = 0;

        for (int i = 1; i <= n; i++) {

            if (i & parityPosition) {
                parity ^= received[i];
            }
        }

        if (parity) {
            errorPosition += parityPosition;
        }
    }

    cout << "\n--- Receiver Output ---" << endl;

    // Detect and correct error
    if (errorPosition == 0) {

        cout << "No error detected!" << endl;
    }

    else if (errorPosition <= n) {

        cout << "Error detected at position: "
             << errorPosition << endl;

        // Correct the erroneous bit
        received[errorPosition] ^= 1;

        cout << "Error corrected successfully!" << endl;
    }

    else {

        cout << "Invalid error position!" << endl;
    }

    // Generate corrected codeword
    string correctedCodeword = "";

    for (int i = n; i >= 1; i--) {

        correctedCodeword +=
            char(received[i] + '0');
    }

    cout << "Corrected Hamming Code: "
         << correctedCodeword << endl;

    // Extract original 8 data bits
    string dataBits = "";

    for (int i = 1; i <= n; i++) {

        if (!isPowerOfTwo(i)) {
            dataBits += char(received[i] + '0');
        }
    }

    // Convert binary data into ASCII value
    int asciiValue = 0;

    for (char bit : dataBits) {

        asciiValue = asciiValue * 2 + (bit - '0');
    }

    cout << "Recovered ASCII Bits: "
         << dataBits << endl;

    cout << "ASCII Value: "
         << asciiValue << endl;

    cout << "Recovered Character: "
         << char(asciiValue) << endl;

    // Prepare response for client
    string response;

    if (errorPosition == 0) {

        response = "No error detected.\n";
    }

    else if (errorPosition <= n) {

        response = "Error detected and corrected at position "
                   + to_string(errorPosition) + ".\n";
    }

    response += "Corrected Codeword: "
                + correctedCodeword + "\n";

    // Send response to client
    if (!sendAll(clientSocket, response)) {
        cout << "Failed to send response!" << endl;
    }

    // Close sockets
    closesocket(clientSocket);
    closesocket(serverSocket);

    WSACleanup();

    return 0;
}
*/
client.cpp
/*
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>

using namespace std;

// Check whether a position is a power of 2
bool isPowerOfTwo(int n) {
    return n > 0 && (n & (n - 1)) == 0;
}

// Send all bytes, handling partial TCP sends
bool sendAll(SOCKET s, const string& data) {
    int total = 0;

    while (total < (int)data.size()) {
        int sent = send(s, data.c_str() + total,
                        (int)data.size() - total, 0);

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        total += sent;
    }

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!";
        return 1;
    }

    // Create TCP socket
    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!";
        WSACleanup();
        return 1;
    }

    // Server address and port
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);
    server.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "Hamming Code Client Started!" << endl;

    // Connect to server
    if (connect(clientSocket, (sockaddr*)&server,
                sizeof(server)) == SOCKET_ERROR) {

        cout << "Connection failed! Start server first.";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server successfully!" << endl;

    // Take character input
    char character;

    cout << "\nEnter a character: ";
    cin >> character;

    // Convert character into 8-bit ASCII binary
    int asciiValue = static_cast<unsigned char>(character);

    string data = "";

    for (int i = 7; i >= 0; i--) {
        data += ((asciiValue >> i) & 1) ? '1' : '0';
    }

    cout << "\nCharacter: " << character << endl;
    cout << "ASCII Value: " << asciiValue << endl;
    cout << "8-bit ASCII Data: " << data << endl;

    // Calculate number of parity bits
    int m = 8;
    int r = 0;

    while ((1 << r) < (m + r + 1)) {
        r++;
    }

    int n = m + r;

    cout << "\nNumber of parity bits: " << r << endl;
    cout << "Total Hamming bits: " << n << endl;

    // Create Hamming array (positions start from 1)
    vector<int> hamming(n + 1, 0);

    int j = 0;

    // Insert data bits at non-power-of-two positions
    for (int i = 1; i <= n; i++) {

        if (!isPowerOfTwo(i)) {
            hamming[i] = data[j] - '0';
            j++;
        }
    }

    // Calculate even parity bits
    for (int p = 0; p < r; p++) {

        int parityPosition = 1 << p;
        int parity = 0;

        for (int i = 1; i <= n; i++) {

            if (i & parityPosition) {
                parity ^= hamming[i];
            }
        }

        hamming[parityPosition] = parity;
    }

    // Generate final Hamming codeword
    string codeword = "";

    for (int i = n; i >= 1; i--) {
        codeword += char(hamming[i] + '0');
    }

    cout << "\nGenerated Hamming Code: "
         << codeword << endl;

    // Ask user whether to introduce an error
    char choice;

    cout << "\nDo you want to introduce an error? (y/n): ";
    cin >> choice;

    if (choice == 'y' || choice == 'Y') {

        int position;

        cout << "Enter error position (1 to " << n << "): ";
        cin >> position;

        if (position < 1 || position > n) {

            cout << "Invalid error position!" << endl;

            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        // Flip selected bit
        int index = n - position;

        codeword[index] =
            (codeword[index] == '0') ? '1' : '0';

        cout << "Modified Hamming Code: "
             << codeword << endl;
    }
    else {
        cout << "No error introduced." << endl;
    }

    // Add newline as message delimiter
    codeword += '\n';

    // Send Hamming codeword to server
    if (!sendAll(clientSocket, codeword)) {

        cout << "Failed to send codeword!";

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nCodeword sent to receiver successfully!" << endl;

    // Receive server response until connection closes
    string response;
    char buffer[200];

    while (true) {

        int bytesReceived = recv(clientSocket, buffer,
                                 sizeof(buffer), 0);

        if (bytesReceived <= 0)
            break;

        response.append(buffer, bytesReceived);
    }

    if (!response.empty()) {
        cout << "\n--- Server Response ---" << endl;
        cout << response << endl;
    }

    // Close socket
    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
*/
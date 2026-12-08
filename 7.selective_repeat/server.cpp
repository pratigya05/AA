
/*
EXPERIMENT 7:
Selective Repeat

COMPILE COMMAND:
g++ server.cpp -o server.exe -lws2_32
g++ client.cpp -o client.exe -lws2_32

RUN COMMAND:
.\server.exe
.\client.exe

IMPORTANT:
Start server before running client.

WIRESHARK:
1. Open Wireshark.
2. Select Npcap Loopback Adapter.
3. Start capturing.
4. Run the server first, then the client.
5. Stop capture after transmission.
6. Apply this display filter:
udp.port == 8080
*/
server.cpp
/*
#include <iostream>
#include <vector>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080

struct Packet {
    int type;       // 1 = DATA, 2 = ACK, 0 = END
    int frameNo;
    int seqNo;
};

int main() {

    WSADATA wsa;
    SOCKET serverSocket;
    sockaddr_in server = {};

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create UDP socket
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Bind socket
    if (bind(
        serverSocket,
        (sockaddr*)&server,
        sizeof(server)
    ) == SOCKET_ERROR) {

        cout << "Bind failed." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int bits, windowSize, lostACK, n;

    cout << "Selective Repeat Server Started!" << endl;

    cout << "Enter number of frames (same as client): ";
    cin >> n;

    cout << "Enter sequence number bits: ";
    cin >> bits;

    if (n < 1 || n > 1000 || bits < 1 || bits > 10) {
        cout << "Invalid input." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    int sequenceSpace = 1 << bits;
    int maxWindow = sequenceSpace / 2;

    cout << "Enter window size (same as client): ";
    cin >> windowSize;

    if (windowSize < 1 || windowSize > maxWindow) {
        cout << "Invalid window size. Maximum allowed: "
             << maxWindow << endl;

        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Enter ACK number to lose (0 for none): ";
    cin >> lostACK;

    if (lostACK < 0 || lostACK > n) {
        cout << "Invalid ACK number." << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Store received frames
    vector<bool> received(n + 1, false);

    // Receiver window base
    int expectedFrame = 1;

    bool ackLossDone = false;

    cout << "\nWaiting for frames..." << endl;

    while (true) {

        Packet packet = {};

        sockaddr_in client = {};
        int clientSize = sizeof(client);

        int bytesReceived = recvfrom(
            serverSocket,
            (char*)&packet,
            sizeof(packet),
            0,
            (sockaddr*)&client,
            &clientSize
        );

        if (bytesReceived == SOCKET_ERROR) {
            cout << "Receive error." << endl;
            break;
        }

        if (bytesReceived != sizeof(packet)) {
            cout << "Invalid packet received." << endl;
            continue;
        }

        // End transmission
        if (packet.type == 0) {
            cout << "\nTransmission completed." << endl;
            break;
        }

        if (packet.type != 1) {
            continue;
        }

        int frame = packet.frameNo;

        cout << "\nReceived Frame " << frame
             << " (Sequence Number "
             << packet.seqNo << ")" << endl;

        // Validate frame number
        if (frame < 1 || frame > n) {
            cout << "Invalid frame number. Discarded." << endl;
            continue;
        }

        // Validate sequence number
        int expectedSeq = (frame - 1) % sequenceSpace;

        if (packet.seqNo != expectedSeq) {
            cout << "Incorrect sequence number. Discarded."
                 << endl;
            continue;
        }

        // Check whether frame is already received
        if (frame < expectedFrame) {

            cout << "Duplicate old frame received." << endl;
        }

        // Check whether frame belongs to receiver window
        else if (frame < expectedFrame + windowSize) {

            if (!received[frame]) {

                received[frame] = true;

                cout << "Frame " << frame
                     << " accepted and buffered." << endl;
            }
            else {

                cout << "Duplicate buffered frame received."
                     << endl;
            }
        }

        else {

            cout << "Frame outside receiver window. "
                 << "Discarded." << endl;

            continue;
        }

        // Send individual ACK
        Packet ack;

        ack.type = 2;
        ack.frameNo = frame;
        ack.seqNo = packet.seqNo;

        // Simulate loss of one ACK
        if (frame == lostACK && !ackLossDone) {

            cout << "ACK " << frame
                 << " intentionally LOST!" << endl;

            ackLossDone = true;
        }
        else {

            int sent = sendto(
                serverSocket,
                (char*)&ack,
                sizeof(ack),
                0,
                (sockaddr*)&client,
                clientSize
            );

            if (sent == SOCKET_ERROR) {
                cout << "Error sending ACK." << endl;
                break;
            }

            cout << "Individual ACK "
                 << frame << " sent." << endl;
        }

        // Deliver consecutive buffered frames in order
        while (expectedFrame <= n &&
               received[expectedFrame]) {

            cout << "Frame " << expectedFrame
                 << " delivered to upper layer." << endl;

            expectedFrame++;
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
*/
client.cpp
/*

#include <iostream>
#include <vector>
#include <chrono>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

#define PORT 8080

struct Packet {
    int type;       // 1 = DATA, 2 = ACK, 0 = END
    int frameNo;
    int seqNo;
};

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in server = {};

    // Initialize Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed." << endl;
        return 1;
    }

    // Create UDP socket
    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed." << endl;
        WSACleanup();
        return 1;
    }

    // Server address
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr("127.0.0.1");
    server.sin_port = htons(PORT);

    int n, bits, windowSize, lostFrame;

    cout << "Selective Repeat Client Started!" << endl;

    cout << "Enter number of frames (1-1000): ";
    cin >> n;

    cout << "Enter sequence number bits (1-10): ";
    cin >> bits;

    if (n < 1 || n > 1000 || bits < 1 || bits > 10) {
        cout << "Invalid input." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    int sequenceSpace = 1 << bits;
    int maxWindow = sequenceSpace / 2;

    cout << "Enter window size (maximum "
         << maxWindow << "): ";
    cin >> windowSize;

    if (windowSize < 1 || windowSize > maxWindow) {
        cout << "Invalid Selective Repeat window size." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Enter frame number to lose (0 for none): ";
    cin >> lostFrame;

    if (lostFrame < 0 || lostFrame > n) {
        cout << "Invalid frame number." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Set receive timeout to 100 milliseconds
    int timeout = 100;

    if (setsockopt(
        clientSocket,
        SOL_SOCKET,
        SO_RCVTIMEO,
        (char*)&timeout,
        sizeof(timeout)
    ) == SOCKET_ERROR) {

        cout << "Could not set socket timeout." << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<bool> sent(n + 1, false);
    vector<bool> acked(n + 1, false);

    vector<chrono::steady_clock::time_point> sendTime(n + 1);

    int base = 1;
    int nextFrame = 1;

    bool lossDone = false;
    bool transmissionFailed = false;

    const int RETRANSMISSION_TIMEOUT = 2000;
    const int MAX_RETRIES = 10;

    vector<int> retryCount(n + 1, 0);

    cout << "\nStarting Selective Repeat transmission..."
         << endl;

    while (base <= n) {

        // Display current sender window
        cout << "\nCurrent Window: ";

        for (int i = base;
             i < base + windowSize && i <= n;
             i++) {

            cout << i << " ";
        }

        cout << endl;

        // Send new frames within the window
        while (nextFrame < base + windowSize &&
               nextFrame <= n) {

            Packet packet;

            packet.type = 1;
            packet.frameNo = nextFrame;
            packet.seqNo = (nextFrame - 1) % sequenceSpace;

            cout << "Sending Frame " << nextFrame
                 << " (Sequence Number "
                 << packet.seqNo << ")";

            sent[nextFrame] = true;

            sendTime[nextFrame] =
                chrono::steady_clock::now();

            // Simulate one-time data frame loss
            if (nextFrame == lostFrame && !lossDone) {

                cout << " -> LOST!" << endl;
                lossDone = true;
            }
            else {

                int result = sendto(
                    clientSocket,
                    (char*)&packet,
                    sizeof(packet),
                    0,
                    (sockaddr*)&server,
                    sizeof(server)
                );

                if (result == SOCKET_ERROR) {
                    cout << "Send failed." << endl;
                    transmissionFailed = true;
                    break;
                }

                cout << " -> Sent" << endl;
            }

            nextFrame++;
        }

        if (transmissionFailed) {
            break;
        }

        // Receive individual ACK
        Packet ack = {};
        sockaddr_in fromAddress;
        int fromLength = sizeof(fromAddress);

        int bytesReceived = recvfrom(
            clientSocket,
            (char*)&ack,
            sizeof(ack),
            0,
            (sockaddr*)&fromAddress,
            &fromLength
        );

        if (bytesReceived == sizeof(ack) &&
            ack.type == 2) {

            int frame = ack.frameNo;

            // Validate ACK and sequence number
            if (frame >= 1 &&
                frame <= n &&
                sent[frame] &&
                !acked[frame] &&
                ack.seqNo == (frame - 1) % sequenceSpace) {

                acked[frame] = true;

                cout << "ACK " << frame
                     << " received for Sequence Number "
                     << ack.seqNo << endl;
            }
            else {
                cout << "Duplicate or invalid ACK received."
                     << endl;
            }
        }

        else if (bytesReceived == SOCKET_ERROR) {

            int error = WSAGetLastError();

            if (error != WSAETIMEDOUT &&
                error != WSAEWOULDBLOCK) {

                cout << "Socket receive error: "
                     << error << endl;

                transmissionFailed = true;
                break;
            }
        }

        // Check each unacknowledged frame's timer
        auto currentTime = chrono::steady_clock::now();

        for (int frame = base;
             frame < nextFrame;
             frame++) {

            if (sent[frame] && !acked[frame]) {

                auto elapsed =
                    chrono::duration_cast<chrono::milliseconds>(
                        currentTime - sendTime[frame]
                    ).count();

                if (elapsed >= RETRANSMISSION_TIMEOUT) {

                    retryCount[frame]++;

                    if (retryCount[frame] > MAX_RETRIES) {

                        cout << "Maximum retries reached for Frame "
                             << frame << endl;

                        transmissionFailed = true;
                        break;
                    }

                    Packet packet;

                    packet.type = 1;
                    packet.frameNo = frame;
                    packet.seqNo =
                        (frame - 1) % sequenceSpace;

                    cout << "\nTIMEOUT for Frame "
                         << frame << endl;

                    cout << "Selective Repeat: "
                         << "Retransmitting ONLY Frame "
                         << frame << endl;

                    int result = sendto(
                        clientSocket,
                        (char*)&packet,
                        sizeof(packet),
                        0,
                        (sockaddr*)&server,
                        sizeof(server)
                    );

                    if (result == SOCKET_ERROR) {
                        cout << "Retransmission failed." << endl;
                        transmissionFailed = true;
                        break;
                    }

                    sendTime[frame] =
                        chrono::steady_clock::now();
                }
            }
        }

        if (transmissionFailed) {
            break;
        }

        // Slide window over consecutively acknowledged frames
        while (base <= n && acked[base]) {
            base++;
        }
    }

    // Send termination signal
    Packet endPacket;

    endPacket.type = 0;
    endPacket.frameNo = -1;
    endPacket.seqNo = -1;

    sendto(
        clientSocket,
        (char*)&endPacket,
        sizeof(endPacket),
        0,
        (sockaddr*)&server,
        sizeof(server)
    );

    if (!transmissionFailed && base > n) {
        cout << "\nAll frames acknowledged successfully!" << endl;
    }
    else {
        cout << "\nTransmission stopped due to an error." << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}

*/
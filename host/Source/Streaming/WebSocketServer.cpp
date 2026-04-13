#include "WebSocketServer.h"
#include <algorithm>

WebSocketServer::WebSocketServer(int p) : juce::Thread("WebSocketServer"), port(p) {}

WebSocketServer::~WebSocketServer() { stop(); }

bool WebSocketServer::start(Callbacks cb)
{
    callbacks = std::move(cb);
    serverSocket = std::make_unique<juce::StreamingSocket>();

    if (!serverSocket->createListener(port))
        return false;

    startThread();
    return true;
}

void WebSocketServer::stop()
{
    signalThreadShouldExit();
    if (serverSocket) serverSocket->close();
    stopThread(2000);

    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto& c : clients)
        c.socket->close();
    clients.clear();
}

void WebSocketServer::run()
{
    juce::Thread::setCurrentThreadName("WS-Accept");

    while (!threadShouldExit())
    {
        // Wait up to 500ms for a new connection
        if (serverSocket->waitUntilReady(true, 500) != 1) continue;

        auto clientSock = std::unique_ptr<juce::StreamingSocket>(serverSocket->waitForNextConnection());
        if (!clientSock) continue;

        std::string remoteAddr = clientSock->getHostName().toStdString();

        // Spawn a per-client thread via a lambda (lightweight)
        auto* rawSock = clientSock.release();
        std::thread([this, rawSock, remoteAddr]() {
            handleConnection(std::unique_ptr<juce::StreamingSocket>(rawSock), remoteAddr);
        }).detach();
    }
}

void WebSocketServer::handleConnection(std::unique_ptr<juce::StreamingSocket> sock,
                                        const std::string& remoteAddr)
{
    std::shared_ptr<ClientSession> session;

    if (callbacks.onClientConnected)
        session = callbacks.onClientConnected(remoteAddr);

    if (!session) return;

    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.push_back({ session->getId(), std::move(sock), session });
    }

    // Socket is now registered — safe to send the initial full state.
    if (callbacks.onClientReady)
        callbacks.onClientReady(session);

    // Find socket pointer for reading (we moved it)
    juce::StreamingSocket* rawSock = nullptr;
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        for (auto& c : clients)
            if (c.clientId == session->getId()) { rawSock = c.socket.get(); break; }
    }
    if (!rawSock) return;

    char buffer[65536];
    while (!threadShouldExit() && rawSock->isConnected())
    {
        int ready = rawSock->waitUntilReady(true, 200);
        if (ready <= 0) continue;

        int bytes = rawSock->read(buffer, sizeof(buffer) - 1, false);
        if (bytes <= 0) break;
        buffer[bytes] = '\0';

        json cmd;
        if (parseCommand(std::string(buffer, bytes), cmd))
        {
            if (callbacks.onCommand)
                callbacks.onCommand(session, cmd);
        }
    }

    // Disconnected
    int clientId = session->getId();
    {
        std::lock_guard<std::mutex> lock(clientsMutex);
        clients.erase(std::remove_if(clients.begin(), clients.end(),
            [clientId](const auto& c) { return c.clientId == clientId; }),
            clients.end());
    }

    if (callbacks.onClientDisconnected)
        callbacks.onClientDisconnected(clientId);
}

void WebSocketServer::sendFullState(int clientId, const FullStateMessage& state)
{
    std::string msg = state.toJson().dump() + "\n";
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto& c : clients)
    {
        if (c.clientId == clientId)
        {
            c.socket->write(msg.c_str(), (int)msg.size());
            break;
        }
    }
}

void WebSocketServer::sendToClient(int clientId, const json& msg)
{
    std::string str = msg.dump() + "\n";
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto& c : clients)
    {
        if (c.clientId == clientId)
        {
            c.socket->write(str.c_str(), (int)str.size());
            break;
        }
    }
}

void WebSocketServer::broadcast(const json& msg)
{
    std::string str = msg.dump() + "\n";
    std::lock_guard<std::mutex> lock(clientsMutex);
    for (auto& c : clients)
        c.socket->write(str.c_str(), (int)str.size());
}

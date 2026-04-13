#pragma once
#include <juce_core/juce_core.h>
#include "../Protocol/ClientSession.h"
#include "../Protocol/Messages.h"
#include <functional>
#include <memory>
#include <vector>
#include <mutex>
#include <unordered_map>

// WebSocket server for bidirectional control between host and mobile clients.
// Runs on a background thread; all callbacks are dispatched on the message thread.
class WebSocketServer : private juce::Thread
{
public:
    struct Callbacks
    {
        // Called when a new client connects. Returns the ClientSession to bind.
        // NOTE: sendFullState cannot be called here — the socket is not yet registered.
        std::function<std::shared_ptr<ClientSession>(const std::string& remoteAddr)> onClientConnected;
        // Called immediately after the client socket is registered.
        // Safe to call sendFullState() here.
        std::function<void(std::shared_ptr<ClientSession>)> onClientReady;
        // Called when a client disconnects.
        std::function<void(int clientId)> onClientDisconnected;
        // Called when a command is received and parsed.
        std::function<void(std::shared_ptr<ClientSession>, const json& cmd)> onCommand;
    };

    explicit WebSocketServer(int port = 8765);
    ~WebSocketServer() override;

    bool start(Callbacks cb);
    void stop();

    // Send full state snapshot to a specific client
    void sendFullState(int clientId, const FullStateMessage& state);

    // Send any JSON message to a specific client
    void sendToClient(int clientId, const json& msg);

    // Broadcast a JSON message to all clients
    void broadcast(const json& msg);

    int getPort() const { return port; }

private:
    void run() override;
    void handleConnection(std::unique_ptr<juce::StreamingSocket> clientSocket,
                          const std::string& remoteAddr);
    void processCommand(std::shared_ptr<ClientSession> session, const json& cmd);

    int       port;
    Callbacks callbacks;

    std::unique_ptr<juce::StreamingSocket> serverSocket;

    struct ConnectedClient
    {
        int                                     clientId;
        std::unique_ptr<juce::StreamingSocket>  socket;
        std::shared_ptr<ClientSession>          session;
    };

    mutable std::mutex                       clientsMutex;
    std::vector<ConnectedClient>             clients;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WebSocketServer)
};

#pragma once
#include <dns_sd.h>
#include <string>

// Advertises the Monithor host on the local network via mDNS/Bonjour.
// Service type: _monithor._tcp
// The TXT record includes the WebSocket port for clients to connect.
class BonjourAdvertiser
{
public:
    BonjourAdvertiser();
    ~BonjourAdvertiser();

    // Starts advertising. Call once the WebSocket server is running.
    bool start(int websocketPort, const std::string& serviceName = "Monithor Host");
    void stop();

    bool isAdvertising() const { return serviceRef != nullptr; }

private:
    static void DNSSD_API registrationCallback(DNSServiceRef,
                                                DNSServiceFlags,
                                                DNSServiceErrorType errorCode,
                                                const char* name,
                                                const char* regtype,
                                                const char* domain,
                                                void* context);

    DNSServiceRef serviceRef = nullptr;
};

#include "BonjourAdvertiser.h"
#include <cstdio>
#include <thread>

BonjourAdvertiser::BonjourAdvertiser() = default;

BonjourAdvertiser::~BonjourAdvertiser() { stop(); }

bool BonjourAdvertiser::start(int websocketPort, const std::string& serviceName)
{
    if (serviceRef) stop();

    // Build TXT record: "port=8765"
    char txtBuf[64];
    snprintf(txtBuf, sizeof(txtBuf), "\x09port=%d", websocketPort);
    uint16_t txtLen = (uint16_t)(1 + websocketPort > 9999 ? 5 : 4);
    // Use DNS-SD TXTRecord API for correctness
    TXTRecordRef txtRecord;
    TXTRecordCreate(&txtRecord, 0, nullptr);
    char portStr[8];
    snprintf(portStr, sizeof(portStr), "%d", websocketPort);
    TXTRecordSetValue(&txtRecord, "port", (uint8_t)strlen(portStr), portStr);

    DNSServiceErrorType err = DNSServiceRegister(
        &serviceRef,
        0,                          // flags
        0,                          // interface (0 = all)
        serviceName.c_str(),        // service name
        "_monithor._tcp",           // service type
        nullptr,                    // domain (default: local.)
        nullptr,                    // host (default: local hostname)
        htons((uint16_t)websocketPort),
        TXTRecordGetLength(&txtRecord),
        TXTRecordGetBytesPtr(&txtRecord),
        registrationCallback,
        this
    );

    TXTRecordDeallocate(&txtRecord);

    if (err != kDNSServiceErr_NoError)
    {
        serviceRef = nullptr;
        return false;
    }

    // Process DNS-SD events on a background thread
    std::thread([this]() {
        while (serviceRef)
            DNSServiceProcessResult(serviceRef);
    }).detach();

    return true;
}

void BonjourAdvertiser::stop()
{
    if (serviceRef)
    {
        DNSServiceRefDeallocate(serviceRef);
        serviceRef = nullptr;
    }
}

void DNSSD_API BonjourAdvertiser::registrationCallback(
    DNSServiceRef, DNSServiceFlags, DNSServiceErrorType errorCode,
    const char* name, const char* regtype, const char* domain, void*)
{
    if (errorCode == kDNSServiceErr_NoError)
        printf("[Bonjour] Registered: %s.%s%s\n", name, regtype, domain);
    else
        printf("[Bonjour] Registration failed: error %d\n", errorCode);
}

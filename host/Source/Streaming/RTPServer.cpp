#include "RTPServer.h"
#include <cstring>
#include <random>

RTPServer::RTPServer() = default;

RTPServer::~RTPServer() { stop(); }

void RTPServer::start()
{
    running = true;
    encodingThread = std::thread(&RTPServer::encodingThreadFunc, this);
}

void RTPServer::stop()
{
    running = false;
    queueCV.notify_all();
    if (encodingThread.joinable())
        encodingThread.join();
}

void RTPServer::syncSessions(const std::vector<std::shared_ptr<ClientSession>>& sessions)
{
    std::lock_guard<std::mutex> lock(streamersMutex);
    streamers.clear();
    accumBuffers.clear();
    accumSamples.clear();

    std::mt19937 rng(std::random_device{}());
    for (auto& session : sessions)
    {
        auto s = std::make_unique<ClientStreamer>();
        s->session = session;
        s->encoder = std::make_unique<ClientOpusEncoder>();
        s->encoder->init(session->getStreamBitrate());
        s->ssrc = rng();
        streamers.push_back(std::move(s));

        juce::AudioBuffer<float> buf(2, ClientOpusEncoder::kFrameSamples * 2);
        buf.clear();
        accumBuffers.push_back(std::move(buf));
        accumSamples.push_back(0);
    }
}

void RTPServer::pushMix(int sessionIndex,
                         std::shared_ptr<ClientSession> session,
                         const juce::AudioBuffer<float>& buffer,
                         int numSamples)
{
    MixJob job;
    job.sessionIndex = sessionIndex;
    job.session      = session;
    job.buffer.makeCopyOf(buffer);
    job.numSamples   = numSamples;

    {
        std::lock_guard<std::mutex> lock(queueMutex);
        jobQueue.push(std::move(job));
    }
    queueCV.notify_one();
}

void RTPServer::encodingThreadFunc()
{
    // Raise thread priority for consistent timing
    juce::Thread::setCurrentThreadName("RTPEncoder");

    uint8_t opusPacket[ClientOpusEncoder::kMaxPacketSize];

    while (running)
    {
        MixJob job;
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            queueCV.wait(lock, [this] { return !jobQueue.empty() || !running; });
            if (!running && jobQueue.empty()) break;
            job = std::move(jobQueue.front());
            jobQueue.pop();
        }

        std::lock_guard<std::mutex> sLock(streamersMutex);
        int si = job.sessionIndex;
        if (si >= (int)streamers.size()) continue;

        auto& streamer = *streamers[si];

        // Accumulate samples until we have a full Opus frame (480 samples)
        auto& accum        = accumBuffers[si];
        int&  accumulated  = accumSamples[si];
        int   srcOffset    = 0;
        int   remaining    = job.numSamples;

        while (remaining > 0)
        {
            int canCopy = std::min(remaining, ClientOpusEncoder::kFrameSamples - accumulated);
            accum.copyFrom(0, accumulated, job.buffer, 0, srcOffset, canCopy);
            accum.copyFrom(1, accumulated, job.buffer, 1, srcOffset, canCopy);
            accumulated += canCopy;
            srcOffset   += canCopy;
            remaining   -= canCopy;

            if (accumulated >= ClientOpusEncoder::kFrameSamples)
            {
                // Update bitrate if changed
                streamer.encoder->setBitrate(streamer.session->getStreamBitrate());

                int encodedBytes = streamer.encoder->encode(accum, opusPacket,
                                                             sizeof(opusPacket));
                if (encodedBytes > 0)
                    sendRTPPacket(streamer, opusPacket, encodedBytes);

                accumulated = 0;
                accum.clear();
            }
        }
    }
}

void RTPServer::sendRTPPacket(ClientStreamer& streamer,
                               const uint8_t* opusData, int opusBytes)
{
    // Build minimal RTP header (RFC 3550)
    uint8_t header[kRTPHeaderSize];
    header[0] = 0x80;                          // V=2, P=0, X=0, CC=0
    header[1] = 96;                            // M=0, PT=96 (dynamic, Opus)
    header[2] = (streamer.seqNum >> 8) & 0xFF;
    header[3] =  streamer.seqNum       & 0xFF;
    header[4] = (streamer.rtpTimestamp >> 24) & 0xFF;
    header[5] = (streamer.rtpTimestamp >> 16) & 0xFF;
    header[6] = (streamer.rtpTimestamp >>  8) & 0xFF;
    header[7] =  streamer.rtpTimestamp        & 0xFF;
    header[8] = (streamer.ssrc >> 24) & 0xFF;
    header[9] = (streamer.ssrc >> 16) & 0xFF;
    header[10]= (streamer.ssrc >>  8) & 0xFF;
    header[11]=  streamer.ssrc        & 0xFF;

    streamer.seqNum++;
    streamer.rtpTimestamp += ClientOpusEncoder::kFrameSamples;

    // Combine header + payload
    std::vector<uint8_t> packet(kRTPHeaderSize + opusBytes);
    std::memcpy(packet.data(), header, kRTPHeaderSize);
    std::memcpy(packet.data() + kRTPHeaderSize, opusData, opusBytes);

    auto& session = *streamer.session;
    streamer.socket.write(session.getRemoteAddress(),
                          session.getStreamPort(),
                          packet.data(), (int)packet.size());

    streamer.packetsSent.fetch_add(1,             std::memory_order_relaxed);
    streamer.bytesSent  .fetch_add(packet.size(), std::memory_order_relaxed);
}

std::vector<RTPServer::ClientStats> RTPServer::getAllClientStats() const
{
    std::lock_guard<std::mutex> lock(streamersMutex);
    std::vector<ClientStats> stats;
    stats.reserve(streamers.size());
    for (auto& s : streamers)
    {
        ClientStats cs;
        cs.clientId    = s->session->getId();
        cs.packetsSent = s->packetsSent.load(std::memory_order_relaxed);
        cs.bytesSent   = s->bytesSent.load(std::memory_order_relaxed);
        stats.push_back(cs);
    }
    return stats;
}

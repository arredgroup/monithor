import 'dart:async';
import 'dart:typed_data';
import 'package:udp/udp.dart';
import 'package:opus_dart/opus_dart.dart';
import 'package:opus_flutter/opus_flutter.dart' as opus_flutter;
import 'package:just_audio/just_audio.dart';

// Receives RTP/UDP packets containing Opus-encoded stereo audio,
// decodes them, and feeds them to the audio player.
class AudioService {
  static const int kSampleRate    = 48000;
  static const int kChannels      = 2;
  static const int kFrameSamples  = 480; // 10ms @ 48kHz
  static const int kRTPHeaderSize = 12;

  UDP? _socket;
  SimpleOpusDecoder? _decoder;
  final _audioPlayer = AudioPlayer();
  Timer? _snapshotTimer;

  // ── Packet stats ─────────────────────────────────────────────────────────────
  int _packetsReceived = 0;
  int _lostPackets     = 0;
  int _expectedSeq     = -1; // -1 = not yet initialised

  int    get packetsReceived => _packetsReceived;
  int    get lostPackets     => _lostPackets;
  double get lossRate {
    final total = _packetsReceived + _lostPackets;
    return total > 0 ? _lostPackets / total : 0.0;
  }

  bool get isReceiving => _socket != null;

  // Rolling 2-minute history (one sample per second, capped at 120 entries)
  final List<double> lossHistory = [];

  Future<void> startReceiving(int localPort) async {
    _packetsReceived = 0;
    _lostPackets     = 0;
    _expectedSeq     = -1;
    lossHistory.clear();

    // Load native opus library
    initOpus(await opus_flutter.load());
    _decoder = SimpleOpusDecoder(sampleRate: kSampleRate, channels: kChannels);

    _socket = await UDP.bind(Endpoint.any(port: Port(localPort)));

    _socket!.asStream().listen((datagram) {
      if (datagram == null) return;
      final data = datagram.data;
      if (data.length <= kRTPHeaderSize) return;

      _packetsReceived++;

      // Parse RTP sequence number (bytes 2–3, big-endian)
      final seq = ((data[2] & 0xFF) << 8) | (data[3] & 0xFF);

      if (_expectedSeq < 0) {
        // First packet — initialise
        _expectedSeq = (seq + 1) & 0xFFFF;
      } else {
        // gap > 0 means dropped packets; use 16-bit wrapping arithmetic
        final gap = (seq - _expectedSeq) & 0xFFFF;
        if (gap > 0 && gap < 0x8000) {
          // Normal forward gap: packets were lost
          _lostPackets += gap;
        }
        _expectedSeq = (seq + 1) & 0xFFFF;
      }

      // Decode Opus → PCM float32
      try {
        final opusPayload = data.sublist(kRTPHeaderSize);
        final pcmFloat = _decoder!.decodeFloat(input: opusPayload);
        _feedAudio(pcmFloat);
      } catch (_) {}
    });

    // Snapshot loss rate into history every second
    _snapshotTimer = Timer.periodic(const Duration(seconds: 1), (_) {
      lossHistory.add(lossRate);
      if (lossHistory.length > 120) lossHistory.removeAt(0);
    });
  }

  void _feedAudio(Float32List pcmFloat) {
    final int16 = Int16List(pcmFloat.length);
    for (int i = 0; i < pcmFloat.length; i++) {
      int16[i] = (pcmFloat[i].clamp(-1.0, 1.0) * 32767).round();
    }
    _onPCMReady?.call(int16);
  }

  void Function(Int16List pcm)? _onPCMReady;
  void setPCMCallback(void Function(Int16List pcm) cb) => _onPCMReady = cb;

  void stopReceiving() {
    _snapshotTimer?.cancel();
    _snapshotTimer = null;
    _socket?.close();
    _socket = null;
    _decoder = null;
  }

  void dispose() {
    stopReceiving();
    _audioPlayer.dispose();
  }
}

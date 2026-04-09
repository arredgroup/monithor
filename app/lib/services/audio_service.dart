import 'dart:async';
import 'dart:typed_data';
import 'package:udp/udp.dart';
import 'package:opus_dart/opus_dart.dart';
import 'package:just_audio/just_audio.dart';

// Receives RTP/UDP packets containing Opus-encoded stereo audio,
// decodes them, and feeds them to the audio player.
class AudioService {
  static const int kSampleRate   = 48000;
  static const int kChannels     = 2;
  static const int kFrameSamples = 480; // 10ms @ 48kHz
  static const int kRTPHeaderSize = 12;

  UDP? _socket;
  SimpleOpusDecoder? _decoder;
  final _audioPlayer = AudioPlayer();
  StreamController<Uint8List>? _pcmController;

  bool get isReceiving => _socket != null;

  Future<void> startReceiving(int localPort) async {
    initOpus();
    _decoder = SimpleOpusDecoder(sampleRate: kSampleRate, channels: kChannels);

    _socket = await UDP.bind(Endpoint.any(port: Port(localPort)));

    _socket!.asStream().listen((datagram) {
      if (datagram == null) return;
      final data = datagram.data;
      if (data.length <= kRTPHeaderSize) return;

      // Strip RTP header
      final opusPayload = data.sublist(kRTPHeaderSize);

      // Decode Opus → PCM float32
      try {
        final pcmFloat = _decoder!.decodeFloat(
          input: opusPayload,
          frameSize: kFrameSamples,
        );
        // Convert to Int16 for playback
        _feedAudio(pcmFloat);
      } catch (_) {}
    });
  }

  void _feedAudio(Float32List pcmFloat) {
    // Convert float32 interleaved → int16 interleaved for audio output
    final int16 = Int16List(pcmFloat.length);
    for (int i = 0; i < pcmFloat.length; i++) {
      int16[i] = (pcmFloat[i].clamp(-1.0, 1.0) * 32767).round();
    }
    // TODO: Route to low-latency output via platform channel or AudioTrack
    // For now, the PCM data is available for integration with native audio
    _onPCMReady?.call(int16);
  }

  // Optional callback for PCM data (for custom playback integration)
  void Function(Int16List pcm)? _onPCMReady;
  void setPCMCallback(void Function(Int16List pcm) cb) => _onPCMReady = cb;

  void stopReceiving() {
    _socket?.close();
    _socket = null;
    _decoder = null;
  }

  void dispose() {
    stopReceiving();
    _audioPlayer.dispose();
  }
}

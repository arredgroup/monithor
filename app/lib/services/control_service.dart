import 'dart:async';
import 'dart:convert';
import 'package:web_socket_channel/web_socket_channel.dart';
import '../models/channel_model.dart';
import '../models/eq_model.dart';

class FullState {
  final List<ChannelModel> channels;
  final List<EQBand> eq;
  final CompressorModel compressor;
  final int streamPort;
  final int bitrateKbps;

  const FullState({
    required this.channels,
    required this.eq,
    required this.compressor,
    required this.streamPort,
    required this.bitrateKbps,
  });

  factory FullState.fromJson(Map<String, dynamic> j) => FullState(
        channels:   (j['channels'] as List).map((e) => ChannelModel.fromJson(e)).toList(),
        eq:         (j['eq']       as List).map((e) => EQBand.fromJson(e)).toList(),
        compressor: CompressorModel.fromJson(j['compressor']),
        streamPort: j['stream_port'] as int,
        bitrateKbps: j['bitrate_kbps'] as int? ?? 192,
      );
}

class ControlService {
  WebSocketChannel? _channel;
  final _stateController = StreamController<FullState>.broadcast();
  Stream<FullState> get stateStream => _stateController.stream;

  bool get isConnected => _channel != null;

  void connect(String address, int port) {
    final uri = Uri.parse('ws://$address:$port');
    _channel = WebSocketChannel.connect(uri);

    _channel!.stream.listen(
      (data) {
        try {
          final json = jsonDecode(data as String) as Map<String, dynamic>;
          if (json['type'] == 'FULL_STATE') {
            _stateController.add(FullState.fromJson(json));
          }
        } catch (_) {}
      },
      onDone:  disconnect,
      onError: (_) => disconnect(),
    );
  }

  void disconnect() {
    _channel?.sink.close();
    _channel = null;
  }

  void _send(Map<String, dynamic> cmd) {
    _channel?.sink.add(jsonEncode(cmd));
  }

  void setChannelVolume(int channel, double value) =>
      _send({'cmd': 'SET_CHANNEL_VOLUME', 'channel': channel, 'value': value});

  void setChannelPan(int channel, double value) =>
      _send({'cmd': 'SET_CHANNEL_PAN', 'channel': channel, 'value': value});

  void muteChannel(int channel, bool muted) =>
      _send({'cmd': 'MUTE_CHANNEL', 'channel': channel, 'muted': muted});

  void setEQBand(int band, double gainDb) =>
      _send({'cmd': 'SET_EQ_BAND', 'band': band, 'gain_db': gainDb});

  void setCompressor(CompressorModel comp) =>
      _send({'cmd': 'SET_COMPRESSOR', ...comp.toJson()});

  void setStreamBitrate(int kbps) =>
      _send({'cmd': 'SET_STREAM_BITRATE', 'kbps': kbps});

  void dispose() {
    disconnect();
    _stateController.close();
  }
}

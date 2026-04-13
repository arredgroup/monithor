import 'dart:async';
import 'dart:convert';
import 'dart:io';
import 'package:shared_preferences/shared_preferences.dart';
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
        channels:    (j['channels'] as List).map((e) => ChannelModel.fromJson(e)).toList(),
        eq:          (j['eq']       as List).map((e) => EQBand.fromJson(e)).toList(),
        compressor:  CompressorModel.fromJson(j['compressor']),
        streamPort:  j['stream_port'] as int,
        bitrateKbps: j['bitrate_kbps'] as int? ?? 192,
      );
}

// Communicates with the Monithor host over a raw TCP socket.
// The host sends newline-delimited JSON; commands are sent the same way.
class ControlService {
  Socket? _socket;
  final _stateController   = StreamController<FullState>.broadcast();
  final _errorController   = StreamController<String>.broadcast();
  final _rmsController     = StreamController<List<double>>.broadcast();
  final _latencyController = StreamController<int>.broadcast();

  Stream<FullState>    get stateStream   => _stateController.stream;
  Stream<String>       get errorStream   => _errorController.stream;
  Stream<List<double>> get rmsStream     => _rmsController.stream;
  /// Emits round-trip time in milliseconds after each PONG reply.
  Stream<int>          get latencyStream => _latencyController.stream;

  int _lastLatencyMs = -1;
  /// Last measured RTT in ms. -1 = not yet measured.
  int get latencyMs => _lastLatencyMs;

  bool get isConnected => _socket != null;

  Timer? _pingTimer;

  Future<void> connect(String address, int port) async {
    try {
      _socket = await Socket.connect(address, port,
          timeout: const Duration(seconds: 5));

      _socket!
          .cast<List<int>>()
          .transform(utf8.decoder)
          .transform(const LineSplitter())
          .listen(
            _onLine,
            onDone:  () => _handleDisconnect('Connection closed'),
            onError: (_) => _handleDisconnect('Connection error'),
            cancelOnError: false,
          );

      // Start periodic ping once connected
      _pingTimer = Timer.periodic(const Duration(seconds: 2), (_) => ping());
    } catch (e) {
      _socket = null;
      _errorController.add('Could not connect: $e');
    }
  }

  /// Sends a PING and measures RTT when the host replies with PONG.
  void ping() {
    final ts = DateTime.now().millisecondsSinceEpoch;
    _send({'cmd': 'PING', 'ts': ts});
  }

  void _onLine(String line) {
    if (line.trim().isEmpty) return;
    try {
      final json = jsonDecode(line) as Map<String, dynamic>;
      switch (json['type'] as String?) {
        case 'FULL_STATE':
          _stateController.add(FullState.fromJson(json));
          SharedPreferences.getInstance().then(
              (prefs) => prefs.setString('monithor_last_state', line));
        case 'RMS_UPDATE':
          final levels = (json['levels'] as List)
              .map((e) => (e as num).toDouble())
              .toList();
          _rmsController.add(levels);
        case 'PONG':
          final sentTs = (json['ts'] as num).toInt();
          final rtt    = DateTime.now().millisecondsSinceEpoch - sentTs;
          _lastLatencyMs = rtt;
          _latencyController.add(rtt);
      }
    } catch (_) {}
  }

  void _handleDisconnect(String reason) {
    _pingTimer?.cancel();
    _pingTimer = null;
    _socket?.destroy();
    _socket = null;
    _lastLatencyMs = -1;
    _errorController.add(reason);
  }

  void disconnect() {
    _pingTimer?.cancel();
    _pingTimer = null;
    _socket?.destroy();
    _socket = null;
  }

  void _send(Map<String, dynamic> cmd) {
    if (_socket == null) return;
    try {
      _socket!.write('${jsonEncode(cmd)}\n');
    } catch (_) {}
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

  Future<void> loadCachedState() async {
    try {
      final prefs = await SharedPreferences.getInstance();
      final raw = prefs.getString('monithor_last_state');
      if (raw != null) {
        final j = jsonDecode(raw) as Map<String, dynamic>;
        if (j['type'] == 'FULL_STATE') {
          _stateController.add(FullState.fromJson(j));
        }
      }
    } catch (_) {}
  }

  void dispose() {
    disconnect();
    _stateController.close();
    _errorController.close();
    _rmsController.close();
    _latencyController.close();
  }
}

import 'dart:async';
import 'dart:math';
import 'package:flutter/material.dart';
import '../services/control_service.dart';
import '../services/audio_service.dart';
import '../services/discovery_service.dart';

class DebugTab extends StatefulWidget {
  final ControlService control;
  final AudioService   audio;
  final DiscoveredHost host;

  const DebugTab({
    super.key,
    required this.control,
    required this.audio,
    required this.host,
  });

  @override
  State<DebugTab> createState() => _DebugTabState();
}

class _DebugTabState extends State<DebugTab> {
  // RTT history: up to 60 readings (2-minute window at 2s ping interval)
  final _rttHistory = <double>[];
  int    _latencyMs  = -1;

  // Packet loss history: sampled from AudioService every second
  int    _packetsRecv = 0;
  int    _lostPackets = 0;

  int    _bitrateKbps = 192;

  Timer? _statsTimer;
  StreamSubscription<int>? _latencySub;

  @override
  void initState() {
    super.initState();
    _latencyMs = widget.control.latencyMs;

    _latencySub = widget.control.latencyStream.listen((rtt) {
      if (!mounted) return;
      setState(() {
        _latencyMs = rtt;
        _rttHistory.add(rtt.toDouble());
        if (_rttHistory.length > 60) _rttHistory.removeAt(0);
      });
    });

    _statsTimer = Timer.periodic(const Duration(seconds: 1), (_) {
      if (!mounted) return;
      setState(() {
        _packetsRecv = widget.audio.packetsReceived;
        _lostPackets = widget.audio.lostPackets;
      });
    });
  }

  @override
  void dispose() {
    _latencySub?.cancel();
    _statsTimer?.cancel();
    super.dispose();
  }

  Color _latencyColor(int ms) {
    if (ms < 0)   return Colors.white38;
    if (ms <= 20) return Colors.greenAccent;
    if (ms <= 50) return Colors.amberAccent;
    return Colors.redAccent;
  }

  Color _lossColor(double rate) {
    if (rate <= 0.0)  return Colors.greenAccent;
    if (rate <= 0.01) return Colors.amberAccent;
    return Colors.redAccent;
  }

  @override
  Widget build(BuildContext context) {
    final connected  = widget.control.isConnected;
    final lossRate   = widget.audio.lossRate;
    final lossHist   = List<double>.from(widget.audio.lossHistory);

    return SingleChildScrollView(
      padding: const EdgeInsets.all(16),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          // ── Connection ─────────────────────────────────────────────────────
          _SectionHeader('Connection'),
          _InfoCard(children: [
            _Row(
              label: 'Status',
              value: connected ? 'Connected' : 'Disconnected',
              valueColor: connected ? Colors.greenAccent : Colors.redAccent,
              leading: Icon(Icons.circle, size: 10,
                  color: connected ? Colors.greenAccent : Colors.redAccent),
            ),
            _Row(label: 'Host',    value: widget.host.name),
            _Row(label: 'Address', value: '${widget.host.address}:${widget.host.port}'),
          ]),
          const SizedBox(height: 20),

          // ── Network Latency ────────────────────────────────────────────────
          _SectionHeader('Network Latency (RTT)'),
          _InfoCard(children: [
            Row(children: [
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      _latencyMs < 0 ? '-- ms' : '$_latencyMs ms',
                      style: TextStyle(
                        fontSize: 32, fontWeight: FontWeight.bold,
                        color: _latencyColor(_latencyMs),
                        fontFamily: 'monospace',
                      ),
                    ),
                    Text(
                      _latencyMs < 0 ? 'Waiting for first ping…'
                          : _latencyMs <= 20 ? 'Excellent'
                          : _latencyMs <= 50 ? 'Good'
                          : 'High latency',
                      style: TextStyle(fontSize: 11, color: _latencyColor(_latencyMs)),
                    ),
                  ],
                ),
              ),
              ElevatedButton.icon(
                style: ElevatedButton.styleFrom(
                  backgroundColor: const Color(0xff1a1a2e),
                  foregroundColor: Colors.white70,
                ),
                icon: const Icon(Icons.network_ping, size: 16),
                label: const Text('Ping'),
                onPressed: connected ? () => widget.control.ping() : null,
              ),
            ]),
            if (_rttHistory.isNotEmpty) ...[
              const SizedBox(height: 12),
              SizedBox(
                height: 70,
                child: _SparklineChart(
                  data: _rttHistory,
                  maxY: 200,
                  unit: 'ms',
                  colorFn: (v) => v <= 20 ? Colors.greenAccent
                      : v <= 50 ? Colors.amberAccent
                      : Colors.redAccent,
                ),
              ),
            ],
          ]),
          const SizedBox(height: 20),

          // ── Packet Loss ────────────────────────────────────────────────────
          _SectionHeader('Packet Loss'),
          _InfoCard(children: [
            Row(children: [
              Expanded(
                child: Column(
                  crossAxisAlignment: CrossAxisAlignment.start,
                  children: [
                    Text(
                      '${(lossRate * 100).toStringAsFixed(1)}%',
                      style: TextStyle(
                        fontSize: 32, fontWeight: FontWeight.bold,
                        color: _lossColor(lossRate), fontFamily: 'monospace',
                      ),
                    ),
                    Text(
                      lossRate <= 0 ? 'No loss detected'
                          : lossRate <= 0.01 ? 'Acceptable'
                          : 'High loss — check network',
                      style: TextStyle(fontSize: 11, color: _lossColor(lossRate)),
                    ),
                  ],
                ),
              ),
              Column(
                crossAxisAlignment: CrossAxisAlignment.end,
                children: [
                  Text('Recv: $_packetsRecv',
                      style: const TextStyle(color: Colors.white54, fontSize: 11)),
                  Text('Lost: $_lostPackets',
                      style: TextStyle(
                          color: _lostPackets > 0 ? Colors.redAccent : Colors.white38,
                          fontSize: 11)),
                ],
              ),
            ]),
            if (lossHist.isNotEmpty) ...[
              const SizedBox(height: 12),
              SizedBox(
                height: 60,
                child: _SparklineChart(
                  data: lossHist.map((v) => v * 100).toList(), // convert to %
                  maxY: 10,
                  unit: '%',
                  colorFn: (v) => v <= 0 ? Colors.greenAccent
                      : v <= 1 ? Colors.amberAccent
                      : Colors.redAccent,
                ),
              ),
            ],
          ]),
          const SizedBox(height: 20),

          // ── Stream Bitrate ─────────────────────────────────────────────────
          _SectionHeader('Stream Bitrate'),
          _InfoCard(children: [
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                const Text('Quality',
                    style: TextStyle(color: Colors.white54, fontSize: 13)),
                Text('$_bitrateKbps kbps',
                    style: const TextStyle(
                        color: Colors.white, fontSize: 13, fontWeight: FontWeight.bold)),
              ],
            ),
            Slider(
              value: _bitrateKbps.toDouble(),
              min: 90, max: 192, divisions: 17,
              label: '$_bitrateKbps kbps',
              activeColor: Colors.greenAccent,
              inactiveColor: Colors.white12,
              onChanged: (v) => setState(() => _bitrateKbps = v.round()),
              onChangeEnd: (v) => widget.control.setStreamBitrate(v.round()),
            ),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: const [
                Text('90 kbps\nLow',
                    style: TextStyle(color: Colors.white38, fontSize: 10),
                    textAlign: TextAlign.center),
                Text('192 kbps\nHigh',
                    style: TextStyle(color: Colors.white38, fontSize: 10),
                    textAlign: TextAlign.center),
              ],
            ),
          ]),
          const SizedBox(height: 20),

          // ── Audio Stats ────────────────────────────────────────────────────
          _SectionHeader('Audio Pipeline'),
          _InfoCard(children: [
            _Row(label: 'Sample rate',  value: '${AudioService.kSampleRate ~/ 1000} kHz'),
            _Row(label: 'Channels',     value: '${AudioService.kChannels} (stereo)'),
            _Row(label: 'Frame size',   value: '${AudioService.kFrameSamples} samples (10 ms)'),
            _Row(label: 'Codec',        value: 'Opus'),
          ]),
        ],
      ),
    );
  }
}

// ── Sparkline chart (CustomPainter, no external package) ─────────────────────

class _SparklineChart extends StatelessWidget {
  final List<double> data;
  final double maxY;
  final String unit;
  final Color Function(double value) colorFn;

  const _SparklineChart({
    required this.data,
    required this.maxY,
    required this.unit,
    required this.colorFn,
  });

  @override
  Widget build(BuildContext context) {
    return CustomPaint(
      painter: _SparklinePainter(
        data: data,
        maxY: maxY,
        unit: unit,
        colorFn: colorFn,
      ),
      child: const SizedBox.expand(),
    );
  }
}

class _SparklinePainter extends CustomPainter {
  final List<double> data;
  final double maxY;
  final String unit;
  final Color Function(double) colorFn;

  const _SparklinePainter({
    required this.data,
    required this.maxY,
    required this.unit,
    required this.colorFn,
  });

  @override
  void paint(Canvas canvas, Size size) {
    const labelW = 32.0;
    final chartW = size.width - labelW;
    final chartH = size.height;

    // Background
    canvas.drawRect(
      Rect.fromLTWH(0, 0, chartW, chartH),
      Paint()..color = const Color(0xff1a1a2e),
    );

    // Grid lines
    final gridPaint = Paint()
      ..color = const Color(0x22ffffff)
      ..strokeWidth = 0.5;

    for (int i = 1; i <= 3; i++) {
      final y = chartH * i / 4;
      canvas.drawLine(Offset(0, y), Offset(chartW, y), gridPaint);
    }

    if (data.length < 2) {
      // Not enough data yet — draw placeholder
      final tp = TextPainter(
        text: const TextSpan(
            text: 'Collecting data…',
            style: TextStyle(color: Color(0x55ffffff), fontSize: 10)),
        textDirection: TextDirection.ltr,
      )..layout();
      tp.paint(canvas, Offset((chartW - tp.width) / 2, (chartH - tp.height) / 2));
      _drawYLabels(canvas, size, labelW, chartH);
      return;
    }

    final n = data.length;
    Offset? prev;

    for (int i = 0; i < n; i++) {
      final x = chartW * i / (n - 1);
      final v = data[i].clamp(0.0, maxY);
      final y = chartH * (1.0 - v / maxY);
      final pt = Offset(x, y);
      final color = colorFn(data[i]);

      if (prev != null) {
        canvas.drawLine(
          prev, pt,
          Paint()
            ..color = color.withOpacity(0.7)
            ..strokeWidth = 1.5
            ..strokeCap = StrokeCap.round,
        );
      }
      // Dot at each sample
      canvas.drawCircle(pt, 2.5, Paint()..color = color);
      prev = pt;
    }

    _drawYLabels(canvas, size, labelW, chartH);
  }

  void _drawYLabels(Canvas canvas, Size size, double labelW, double chartH) {
    final labels = [
      (maxY,     '${_fmt(maxY)}$unit'),
      (maxY / 2, '${_fmt(maxY / 2)}$unit'),
      (0.0,      '0$unit'),
    ];

    for (final (val, text) in labels) {
      final y = chartH * (1.0 - val / maxY);
      final tp = TextPainter(
        text: TextSpan(
            text: text,
            style: const TextStyle(color: Color(0x88aaaaaa), fontSize: 9)),
        textDirection: TextDirection.ltr,
      )..layout(maxWidth: labelW - 2);
      tp.paint(canvas,
          Offset(size.width - labelW + 2, y - tp.height / 2));
    }
  }

  String _fmt(double v) {
    if (v >= 100) return v.round().toString();
    if (v >= 10)  return v.toStringAsFixed(0);
    return v.toStringAsFixed(1);
  }

  @override
  bool shouldRepaint(_SparklinePainter old) =>
      old.data != data || old.maxY != maxY;
}

// ── Shared helpers ────────────────────────────────────────────────────────────

class _SectionHeader extends StatelessWidget {
  final String title;
  const _SectionHeader(this.title);

  @override
  Widget build(BuildContext context) => Padding(
        padding: const EdgeInsets.only(bottom: 8),
        child: Text(title.toUpperCase(),
            style: const TextStyle(
              color: Colors.white54, fontSize: 11,
              fontWeight: FontWeight.bold, letterSpacing: 1.2,
            )),
      );
}

class _InfoCard extends StatelessWidget {
  final List<Widget> children;
  const _InfoCard({required this.children});

  @override
  Widget build(BuildContext context) => Container(
        width: double.infinity,
        padding: const EdgeInsets.all(14),
        decoration: BoxDecoration(
          color: const Color(0xff313244),
          borderRadius: BorderRadius.circular(12),
        ),
        child: Column(crossAxisAlignment: CrossAxisAlignment.start, children: children),
      );
}

class _Row extends StatelessWidget {
  final String  label;
  final String  value;
  final Color?  valueColor;
  final Widget? leading;

  const _Row({required this.label, required this.value,
      this.valueColor, this.leading});

  @override
  Widget build(BuildContext context) => Padding(
        padding: const EdgeInsets.symmetric(vertical: 4),
        child: Row(children: [
          if (leading != null) ...[leading!, const SizedBox(width: 6)],
          Expanded(child: Text(label,
              style: const TextStyle(color: Colors.white54, fontSize: 13))),
          Text(value,
              style: TextStyle(
                color: valueColor ?? Colors.white,
                fontSize: 13, fontWeight: FontWeight.w500,
              )),
        ]),
      );
}

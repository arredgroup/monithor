import 'dart:math';
import 'package:flutter/material.dart';
import '../models/channel_model.dart';
import '../models/eq_model.dart';
import '../services/control_service.dart';
import '../services/discovery_service.dart';
import '../services/audio_service.dart';
import 'eq_screen.dart';
import 'compressor_screen.dart';
import 'debug_tab.dart';

class MixerScreen extends StatefulWidget {
  final DiscoveredHost host;
  const MixerScreen({super.key, required this.host});

  @override
  State<MixerScreen> createState() => _MixerScreenState();
}

class _MixerScreenState extends State<MixerScreen> {
  final _control = ControlService();
  final _audio   = AudioService();

  List<ChannelModel>  _channels   = [];
  List<EQBand>        _eq         = [];
  CompressorModel     _compressor = CompressorModel();

  String? _errorMessage;
  int     _tabIndex = 0;

  @override
  void initState() {
    super.initState();

    _control.loadCachedState();

    _control.errorStream.listen((err) {
      if (!mounted) return;
      setState(() => _errorMessage = err);
    });

    _control.stateStream.listen((state) {
      if (!mounted) return;
      setState(() {
        _errorMessage = null;
        _channels    = state.channels;
        _eq          = state.eq;
        _compressor  = state.compressor;
      });
      _audio.startReceiving(state.streamPort);
    });

    _control.rmsStream.listen((levels) {
      if (!mounted || _channels.isEmpty) return;
      bool changed = false;
      for (int i = 0; i < levels.length && i < _channels.length; i++) {
        _channels[i].rmsLevel = levels[i];
        changed = true;
      }
      if (changed) setState(() {});
    });

    _control.connect(widget.host.address, widget.host.port);
  }

  @override
  void dispose() {
    _control.dispose();
    _audio.dispose();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xff1e1e2e),
      appBar: AppBar(
        backgroundColor: const Color(0xff181825),
        title: Text(widget.host.name, style: const TextStyle(color: Colors.white)),
        actions: [
          IconButton(
            icon: const Icon(Icons.equalizer, color: Colors.white),
            tooltip: 'EQ',
            onPressed: _channels.isEmpty ? null : () => Navigator.push(context,
              MaterialPageRoute(builder: (_) => EQScreen(eq: _eq, control: _control))),
          ),
          IconButton(
            icon: const Icon(Icons.compress, color: Colors.white),
            tooltip: 'Compresor',
            onPressed: _channels.isEmpty ? null : () => Navigator.push(context,
              MaterialPageRoute(builder: (_) => CompressorScreen(
                compressor: _compressor, control: _control))),
          ),
        ],
      ),
      bottomNavigationBar: BottomNavigationBar(
        currentIndex: _tabIndex,
        onTap: (i) => setState(() => _tabIndex = i),
        backgroundColor: const Color(0xff181825),
        selectedItemColor: Colors.greenAccent,
        unselectedItemColor: Colors.white38,
        items: const [
          BottomNavigationBarItem(icon: Icon(Icons.tune),       label: 'Mixer'),
          BottomNavigationBarItem(icon: Icon(Icons.bug_report), label: 'Debug'),
        ],
      ),
      body: _channels.isEmpty
          ? Center(
              child: _errorMessage != null
                  ? Column(
                      mainAxisSize: MainAxisSize.min,
                      children: [
                        const Icon(Icons.wifi_off, size: 48, color: Colors.redAccent),
                        const SizedBox(height: 12),
                        Text(_errorMessage!,
                            style: const TextStyle(color: Colors.white54),
                            textAlign: TextAlign.center),
                        const SizedBox(height: 16),
                        ElevatedButton(
                          onPressed: () {
                            setState(() { _errorMessage = null; });
                            _control.connect(widget.host.address, widget.host.port);
                          },
                          child: const Text('Reintentar'),
                        ),
                      ],
                    )
                  : const CircularProgressIndicator(color: Colors.greenAccent),
            )
          : IndexedStack(
              index: _tabIndex,
              children: [
                _buildMixerTab(),
                DebugTab(control: _control, audio: _audio, host: widget.host),
              ],
            ),
    );
  }

  Widget _buildMixerTab() {
    return ListView.builder(
      scrollDirection: Axis.horizontal,
      padding: const EdgeInsets.all(8),
      itemCount: _channels.length,
      itemBuilder: (_, i) => _ChannelFader(
        key: ValueKey(_channels[i].id),
        channel: _channels[i],
        onVolumeChanged: (v) {
          _channels[i].volume = v;
          _control.setChannelVolume(_channels[i].id, v);
        },
        onPanChanged: (v) {
          _channels[i].pan = v;
          _control.setChannelPan(_channels[i].id, v);
        },
        onMuteToggled: () {
          setState(() => _channels[i].muted = !_channels[i].muted);
          _control.muteChannel(_channels[i].id, _channels[i].muted);
        },
      ),
    );
  }
}

// ── Channel fader strip ────────────────────────────────────────────────────────

class _ChannelFader extends StatefulWidget {
  final ChannelModel channel;
  final ValueChanged<double> onVolumeChanged;
  final ValueChanged<double> onPanChanged;
  final VoidCallback onMuteToggled;

  const _ChannelFader({
    super.key,
    required this.channel,
    required this.onVolumeChanged,
    required this.onPanChanged,
    required this.onMuteToggled,
  });

  @override
  State<_ChannelFader> createState() => _ChannelFaderState();
}

class _ChannelFaderState extends State<_ChannelFader> {
  late double _volume;
  late double _pan;

  @override
  void initState() {
    super.initState();
    _volume = widget.channel.volume;
    _pan    = widget.channel.pan;
  }

  @override
  void didUpdateWidget(_ChannelFader old) {
    super.didUpdateWidget(old);
    if (old.channel.id != widget.channel.id) {
      _volume = widget.channel.volume;
      _pan    = widget.channel.pan;
    }
  }

  @override
  Widget build(BuildContext context) {
    final ch = widget.channel;
    return Container(
      width: 76,
      margin: const EdgeInsets.symmetric(horizontal: 4),
      decoration: BoxDecoration(
        color: const Color(0xff313244),
        borderRadius: BorderRadius.circular(12),
      ),
      child: Column(
        children: [
          const SizedBox(height: 8),
          Padding(
            padding: const EdgeInsets.symmetric(horizontal: 4),
            child: Text(
              ch.name,
              maxLines: 1,
              overflow: TextOverflow.ellipsis,
              style: const TextStyle(color: Colors.white, fontSize: 10),
            ),
          ),
          const SizedBox(height: 4),
          // Fader + VU meter
          Expanded(
            child: Row(
              crossAxisAlignment: CrossAxisAlignment.stretch,
              children: [
                Expanded(
                  child: RotatedBox(
                    quarterTurns: 3,
                    child: Slider(
                      value: _volume,
                      min: 0.0,
                      max: 2.0,
                      activeColor: ch.muted ? Colors.white24 : Colors.greenAccent,
                      inactiveColor: Colors.white12,
                      onChanged: ch.muted
                          ? null
                          : (v) {
                              setState(() => _volume = v);
                              widget.onVolumeChanged(v);
                            },
                    ),
                  ),
                ),
                Padding(
                  padding: const EdgeInsets.symmetric(vertical: 8, horizontal: 2),
                  child: SizedBox(
                    width: 10,
                    child: _VuMeter(level: ch.rmsLevel),
                  ),
                ),
              ],
            ),
          ),
          Text(
            '${(_volume * 100).round()}%',
            style: const TextStyle(color: Colors.white54, fontSize: 10),
          ),
          const SizedBox(height: 4),
          Row(
            children: [
              const Icon(Icons.keyboard_arrow_left, size: 12, color: Colors.white38),
              Expanded(
                child: Slider(
                  value: _pan,
                  min: -1.0,
                  max: 1.0,
                  activeColor: Colors.blueAccent,
                  inactiveColor: Colors.white12,
                  onChanged: ch.muted
                      ? null
                      : (v) {
                          setState(() => _pan = v);
                          widget.onPanChanged(v);
                        },
                ),
              ),
              const Icon(Icons.keyboard_arrow_right, size: 12, color: Colors.white38),
            ],
          ),
          GestureDetector(
            onTap: widget.onMuteToggled,
            child: Container(
              margin: const EdgeInsets.only(bottom: 8),
              padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
              decoration: BoxDecoration(
                color: ch.muted ? Colors.redAccent : Colors.white12,
                borderRadius: BorderRadius.circular(6),
              ),
              child: Icon(
                ch.muted ? Icons.volume_off : Icons.volume_up,
                size: 14,
                color: Colors.white,
              ),
            ),
          ),
        ],
      ),
    );
  }
}

// ── Segmented VU meter ─────────────────────────────────────────────────────────

class _VuMeter extends StatelessWidget {
  final double level; // linear RMS 0.0 – 1.0
  const _VuMeter({required this.level});

  @override
  Widget build(BuildContext context) {
    final db   = level > 0 ? 20 * log(level) / ln10 : -60.0;
    final norm = ((db + 60.0) / 60.0).clamp(0.0, 1.0);
    return ClipRect(
      child: CustomPaint(
        painter: _VuMeterPainter(norm),
        child: const SizedBox.expand(),
      ),
    );
  }
}

class _VuMeterPainter extends CustomPainter {
  final double level;
  _VuMeterPainter(this.level);

  @override
  void paint(Canvas canvas, Size size) {
    canvas.drawRect(
      Rect.fromLTWH(0, 0, size.width, size.height),
      Paint()..color = const Color(0xff0f0f0f),
    );

    const segH = 3.0, gap = 1.0, step = segH + gap;
    final numSegs  = (size.height / step).floor();
    final fillSegs = (numSegs * level).round();
    final paint    = Paint();

    for (int i = 0; i < fillSegs && i < numSegs; i++) {
      final norm = i / numSegs;
      paint.color = norm >= 0.9
          ? const Color(0xffcc2200)
          : norm >= 0.7
              ? const Color(0xffaaaa00)
              : const Color(0xff3caa3c);
      final y = size.height - (i + 1) * step;
      canvas.drawRect(Rect.fromLTWH(0, y, size.width, segH), paint);
    }
  }

  @override
  bool shouldRepaint(_VuMeterPainter old) => old.level != level;
}

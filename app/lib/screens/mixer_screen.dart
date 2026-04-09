import 'package:flutter/material.dart';
import '../models/channel_model.dart';
import '../models/eq_model.dart';
import '../services/control_service.dart';
import '../services/discovery_service.dart';
import '../services/audio_service.dart';
import 'eq_screen.dart';
import 'compressor_screen.dart';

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
  int                 _bitrateKbps = 192;

  @override
  void initState() {
    super.initState();
    _control.connect(widget.host.address, widget.host.port);

    _control.stateStream.listen((state) {
      if (!mounted) return;
      setState(() {
        _channels    = state.channels;
        _eq          = state.eq;
        _compressor  = state.compressor;
        _bitrateKbps = state.bitrateKbps;
      });
      // Start receiving audio on the allocated stream port
      _audio.startReceiving(state.streamPort);
    });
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
          // EQ button
          IconButton(
            icon: const Icon(Icons.equalizer, color: Colors.white),
            tooltip: 'EQ',
            onPressed: _channels.isEmpty ? null : () => Navigator.push(context,
              MaterialPageRoute(builder: (_) => EQScreen(eq: _eq, control: _control))),
          ),
          // Compressor button
          IconButton(
            icon: const Icon(Icons.compress, color: Colors.white),
            tooltip: 'Compresor',
            onPressed: _channels.isEmpty ? null : () => Navigator.push(context,
              MaterialPageRoute(builder: (_) => CompressorScreen(
                compressor: _compressor, control: _control))),
          ),
        ],
      ),
      body: _channels.isEmpty
          ? const Center(child: CircularProgressIndicator(color: Colors.greenAccent))
          : Column(
              children: [
                _buildBitrateBar(),
                Expanded(child: _buildChannelList()),
              ],
            ),
    );
  }

  Widget _buildBitrateBar() {
    return Container(
      color: const Color(0xff181825),
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 6),
      child: Row(
        children: [
          const Text('Stream:', style: TextStyle(color: Colors.white54, fontSize: 12)),
          Expanded(
            child: Slider(
              value: _bitrateKbps.toDouble(),
              min: 90, max: 192,
              divisions: 17,
              label: '$_bitrateKbps kbps',
              activeColor: Colors.greenAccent,
              inactiveColor: Colors.white12,
              onChanged: (v) => setState(() => _bitrateKbps = v.round()),
              onChangeEnd: (v) => _control.setStreamBitrate(v.round()),
            ),
          ),
          Text('$_bitrateKbps kbps',
              style: const TextStyle(color: Colors.white54, fontSize: 11)),
        ],
      ),
    );
  }

  Widget _buildChannelList() {
    return ListView.builder(
      scrollDirection: Axis.horizontal,
      padding: const EdgeInsets.all(8),
      itemCount: _channels.length,
      itemBuilder: (_, i) => _ChannelFader(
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

class _ChannelFader extends StatelessWidget {
  final ChannelModel channel;
  final ValueChanged<double> onVolumeChanged;
  final ValueChanged<double> onPanChanged;
  final VoidCallback onMuteToggled;

  const _ChannelFader({
    required this.channel,
    required this.onVolumeChanged,
    required this.onPanChanged,
    required this.onMuteToggled,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 72,
      margin: const EdgeInsets.symmetric(horizontal: 4),
      decoration: BoxDecoration(
        color: const Color(0xff313244),
        borderRadius: BorderRadius.circular(12),
      ),
      child: Column(
        children: [
          const SizedBox(height: 8),
          Text(channel.name,
              maxLines: 1,
              overflow: TextOverflow.ellipsis,
              style: const TextStyle(color: Colors.white, fontSize: 10)),
          const SizedBox(height: 4),
          // Volume fader (vertical)
          Expanded(
            child: RotatedBox(
              quarterTurns: 3,
              child: Slider(
                value: channel.volume,
                min: 0.0, max: 2.0,
                activeColor: channel.muted ? Colors.white24 : Colors.greenAccent,
                inactiveColor: Colors.white12,
                onChanged: channel.muted ? null : onVolumeChanged,
              ),
            ),
          ),
          // Volume label
          Text('${(channel.volume * 100).round()}%',
              style: const TextStyle(color: Colors.white54, fontSize: 10)),
          const SizedBox(height: 4),
          // Pan slider
          Slider(
            value: channel.pan,
            min: -1.0, max: 1.0,
            activeColor: Colors.blueAccent,
            inactiveColor: Colors.white12,
            onChanged: channel.muted ? null : onPanChanged,
          ),
          // Mute button
          GestureDetector(
            onTap: onMuteToggled,
            child: Container(
              margin: const EdgeInsets.only(bottom: 8),
              padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
              decoration: BoxDecoration(
                color: channel.muted ? Colors.redAccent : Colors.white12,
                borderRadius: BorderRadius.circular(6),
              ),
              child: Text(channel.muted ? 'MUTE' : 'M',
                  style: const TextStyle(color: Colors.white, fontSize: 10,
                      fontWeight: FontWeight.bold)),
            ),
          ),
        ],
      ),
    );
  }
}

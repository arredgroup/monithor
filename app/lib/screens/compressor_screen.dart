import 'package:flutter/material.dart';
import '../models/eq_model.dart';
import '../services/control_service.dart';

class CompressorScreen extends StatefulWidget {
  final CompressorModel compressor;
  final ControlService control;

  const CompressorScreen({super.key, required this.compressor, required this.control});

  @override
  State<CompressorScreen> createState() => _CompressorScreenState();
}

class _CompressorScreenState extends State<CompressorScreen> {
  late CompressorModel _comp;

  @override
  void initState() {
    super.initState();
    _comp = CompressorModel(
      threshold: widget.compressor.threshold,
      ratio:     widget.compressor.ratio,
      attack:    widget.compressor.attack,
      release:   widget.compressor.release,
      enabled:   widget.compressor.enabled,
    );
  }

  void _send() => widget.control.setCompressor(_comp);

  Widget _row(String label, String valueStr, Widget control, {IconData? icon}) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 8),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Row(children: [
                if (icon != null) ...[
                  Icon(icon, size: 16, color: Colors.white54),
                  const SizedBox(width: 6),
                ],
                Text(label, style: const TextStyle(color: Colors.white, fontSize: 14)),
              ]),
              Text(valueStr, style: const TextStyle(color: Colors.greenAccent, fontSize: 14,
                  fontWeight: FontWeight.bold)),
            ],
          ),
          control,
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xff1e1e2e),
      appBar: AppBar(
        backgroundColor: const Color(0xff181825),
        title: const Row(children: [
          Icon(Icons.compress, color: Colors.white, size: 20),
          SizedBox(width: 8),
          Text('Compressor', style: TextStyle(color: Colors.white)),
        ]),
        actions: [
          Switch(
            value: _comp.enabled,
            activeColor: Colors.greenAccent,
            onChanged: (v) {
              setState(() => _comp.enabled = v);
              _send();
            },
          ),
          Padding(
            padding: const EdgeInsets.only(right: 12),
            child: Icon(
              _comp.enabled ? Icons.power : Icons.power_off,
              color: _comp.enabled ? Colors.greenAccent : Colors.white38,
              size: 22,
            ),
          ),
        ],
      ),
      body: AbsorbPointer(
        absorbing: !_comp.enabled,
        child: Opacity(
          opacity: _comp.enabled ? 1.0 : 0.4,
          child: ListView(
            padding: const EdgeInsets.all(20),
            children: [
              _row(
                'Threshold',
                '${_comp.threshold.toStringAsFixed(1)} dB',
                Slider(
                  value: _comp.threshold,
                  min: -60.0, max: 0.0,
                  activeColor: Colors.greenAccent,
                  inactiveColor: Colors.white12,
                  onChanged: (v) => setState(() => _comp.threshold = v),
                  onChangeEnd: (_) => _send(),
                ),
                icon: Icons.tune,
              ),
              _row(
                'Ratio',
                '${_comp.ratio.toStringAsFixed(1)}:1',
                Slider(
                  value: _comp.ratio,
                  min: 1.0, max: 20.0,
                  divisions: 38,
                  activeColor: Colors.greenAccent,
                  inactiveColor: Colors.white12,
                  onChanged: (v) => setState(() => _comp.ratio = v),
                  onChangeEnd: (_) => _send(),
                ),
                icon: Icons.compress,
              ),
              _row(
                'Attack',
                '${_comp.attack.toStringAsFixed(1)} ms',
                Slider(
                  value: _comp.attack,
                  min: 0.1, max: 100.0,
                  activeColor: Colors.blueAccent,
                  inactiveColor: Colors.white12,
                  onChanged: (v) => setState(() => _comp.attack = v),
                  onChangeEnd: (_) => _send(),
                ),
                icon: Icons.timer,
              ),
              _row(
                'Release',
                '${_comp.release.toStringAsFixed(0)} ms',
                Slider(
                  value: _comp.release,
                  min: 10.0, max: 500.0,
                  activeColor: Colors.blueAccent,
                  inactiveColor: Colors.white12,
                  onChanged: (v) => setState(() => _comp.release = v),
                  onChangeEnd: (_) => _send(),
                ),
                icon: Icons.hourglass_bottom,
              ),
              const SizedBox(height: 20),
              const Text(
                'The compressor acts on your personal final mix\nand does not affect other musicians.',
                style: TextStyle(color: Colors.white38, fontSize: 12),
                textAlign: TextAlign.center,
              ),
            ],
          ),
        ),
      ),
    );
  }
}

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

  Widget _row(String label, String valueStr, Widget control) {
    return Padding(
      padding: const EdgeInsets.symmetric(vertical: 8),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        children: [
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text(label, style: const TextStyle(color: Colors.white, fontSize: 14)),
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
        title: const Text('Compresor', style: TextStyle(color: Colors.white)),
        actions: [
          Switch(
            value: _comp.enabled,
            activeColor: Colors.greenAccent,
            onChanged: (v) {
              setState(() => _comp.enabled = v);
              _send();
            },
          ),
          const Padding(
            padding: EdgeInsets.only(right: 12),
            child: Center(child: Text('ON', style: TextStyle(color: Colors.white54))),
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
              ),
              const SizedBox(height: 20),
              const Text(
                'El compresor actúa sobre tu mix final personal,\nno afecta a otros músicos.',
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

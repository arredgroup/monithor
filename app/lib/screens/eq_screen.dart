import 'package:flutter/material.dart';
import '../models/eq_model.dart';
import '../services/control_service.dart';

class EQScreen extends StatefulWidget {
  final List<EQBand> eq;
  final ControlService control;

  const EQScreen({super.key, required this.eq, required this.control});

  @override
  State<EQScreen> createState() => _EQScreenState();
}

class _EQScreenState extends State<EQScreen> {
  late List<EQBand> _bands;

  static const List<String> _labels = ['80Hz', '250Hz', '1kHz', '4kHz', '12kHz'];

  @override
  void initState() {
    super.initState();
    _bands = List.from(widget.eq);
  }

  void _resetAll() {
    setState(() {
      for (var b in _bands) b.gainDb = 0.0;
    });
    for (var b in _bands) widget.control.setEQBand(b.band, 0.0);
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xff1e1e2e),
      appBar: AppBar(
        backgroundColor: const Color(0xff181825),
        title: const Row(children: [
          Icon(Icons.equalizer, color: Colors.white, size: 20),
          SizedBox(width: 8),
          Text('Graphic EQ', style: TextStyle(color: Colors.white)),
        ]),
        actions: [
          TextButton.icon(
            onPressed: _resetAll,
            icon: const Icon(Icons.refresh, color: Colors.greenAccent, size: 16),
            label: const Text('Reset', style: TextStyle(color: Colors.greenAccent)),
          ),
        ],
      ),
      body: Padding(
        padding: const EdgeInsets.all(24),
        child: Column(
          children: [
            // EQ curve hint (dB labels)
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: const [
                Text('+20 dB', style: TextStyle(color: Colors.white24, fontSize: 10)),
                Text('', style: TextStyle(color: Colors.white24, fontSize: 10)),
              ],
            ),
            Expanded(
              child: Row(
                mainAxisAlignment: MainAxisAlignment.spaceEvenly,
                crossAxisAlignment: CrossAxisAlignment.stretch,
                children: List.generate(_bands.length, (i) {
                  final band = _bands[i];
                  return _BandFader(
                    label: _labels[i],
                    gainDb: band.gainDb,
                    onChanged: (v) {
                      setState(() => band.gainDb = v);
                      widget.control.setEQBand(band.band, v);
                    },
                  );
                }),
              ),
            ),
            const SizedBox(height: 8),
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: const [
                Text('-20 dB', style: TextStyle(color: Colors.white24, fontSize: 10)),
                Text('', style: TextStyle(color: Colors.white24, fontSize: 10)),
              ],
            ),
          ],
        ),
      ),
    );
  }
}

class _BandFader extends StatelessWidget {
  final String label;
  final double gainDb;
  final ValueChanged<double> onChanged;

  const _BandFader({
    required this.label,
    required this.gainDb,
    required this.onChanged,
  });

  @override
  Widget build(BuildContext context) {
    return Column(
      children: [
        Text('${gainDb.toStringAsFixed(1)} dB',
            style: const TextStyle(color: Colors.greenAccent, fontSize: 10)),
        Expanded(
          child: RotatedBox(
            quarterTurns: 3,
            child: Slider(
              value: gainDb,
              min: -20.0, max: 20.0,
              activeColor: gainDb >= 0 ? Colors.greenAccent : Colors.redAccent,
              inactiveColor: Colors.white12,
              onChanged: onChanged,
            ),
          ),
        ),
        Text(label,
            style: const TextStyle(color: Colors.white54, fontSize: 11)),
        const SizedBox(height: 4),
        // Zero marker
        GestureDetector(
          onTap: () => onChanged(0.0),
          child: Container(
            width: 28, height: 28,
            decoration: BoxDecoration(
              color: gainDb.abs() < 0.1 ? Colors.greenAccent : Colors.white12,
              shape: BoxShape.circle,
            ),
            child: Center(child: Icon(Icons.filter_center_focus, size: 14,
                color: gainDb.abs() < 0.1 ? Colors.black : Colors.black54)),
          ),
        ),
      ],
    );
  }
}

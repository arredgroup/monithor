import 'package:flutter/material.dart';
import '../services/discovery_service.dart';
import 'mixer_screen.dart';

class DiscoveryScreen extends StatefulWidget {
  const DiscoveryScreen({super.key});

  @override
  State<DiscoveryScreen> createState() => _DiscoveryScreenState();
}

class _DiscoveryScreenState extends State<DiscoveryScreen> {
  final _discovery = DiscoveryService();
  List<DiscoveredHost> _hosts = [];
  bool _scanning = false;

  @override
  void initState() {
    super.initState();
    _discovery.hostsStream.listen((hosts) {
      if (mounted) setState(() => _hosts = hosts);
    });
    _startScan();
  }

  Future<void> _startScan() async {
    setState(() { _scanning = true; _hosts = []; });
    await _discovery.startDiscovery();
    await Future.delayed(const Duration(seconds: 5));
    if (mounted) setState(() => _scanning = false);
  }

  @override
  void dispose() {
    _discovery.dispose();
    super.dispose();
  }

  void _connect(DiscoveredHost host) {
    Navigator.push(context, MaterialPageRoute(
      builder: (_) => MixerScreen(host: host),
    ));
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: const Color(0xff1e1e2e),
      appBar: AppBar(
        backgroundColor: const Color(0xff181825),
        title: const Text('Monithor', style: TextStyle(color: Colors.white, fontWeight: FontWeight.bold)),
        actions: [
          if (_scanning)
            const Padding(
              padding: EdgeInsets.only(right: 16),
              child: Center(child: SizedBox(width: 20, height: 20,
                child: CircularProgressIndicator(strokeWidth: 2, color: Colors.greenAccent))),
            )
          else
            IconButton(
              icon: const Icon(Icons.refresh, color: Colors.white),
              onPressed: _startScan,
            ),
        ],
      ),
      body: _hosts.isEmpty
          ? Center(
              child: Column(
                mainAxisSize: MainAxisSize.min,
                children: [
                  const Icon(Icons.wifi_find, size: 64, color: Colors.white24),
                  const SizedBox(height: 16),
                  Text(
                    _scanning ? 'Buscando hosts en la red...' : 'No se encontraron hosts.',
                    style: const TextStyle(color: Colors.white54),
                  ),
                ],
              ),
            )
          : ListView.builder(
              padding: const EdgeInsets.all(12),
              itemCount: _hosts.length,
              itemBuilder: (_, i) {
                final host = _hosts[i];
                return Card(
                  color: const Color(0xff313244),
                  margin: const EdgeInsets.symmetric(vertical: 6),
                  child: ListTile(
                    leading: const Icon(Icons.speaker, color: Colors.greenAccent),
                    title: Text(host.name, style: const TextStyle(color: Colors.white)),
                    subtitle: Text('${host.address}:${host.port}',
                        style: const TextStyle(color: Colors.white54, fontSize: 12)),
                    trailing: ElevatedButton(
                      onPressed: () => _connect(host),
                      style: ElevatedButton.styleFrom(backgroundColor: Colors.greenAccent),
                      child: const Text('Conectar', style: TextStyle(color: Colors.black)),
                    ),
                  ),
                );
              },
            ),
    );
  }
}

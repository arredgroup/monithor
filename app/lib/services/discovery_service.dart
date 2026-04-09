import 'dart:async';
import 'package:multicast_dns/multicast_dns.dart';

class DiscoveredHost {
  final String name;
  final String address;
  final int port;

  const DiscoveredHost({
    required this.name,
    required this.address,
    required this.port,
  });
}

class DiscoveryService {
  static const _serviceType = '_monithor._tcp';

  final _hostsController = StreamController<List<DiscoveredHost>>.broadcast();
  Stream<List<DiscoveredHost>> get hostsStream => _hostsController.stream;

  final List<DiscoveredHost> _hosts = [];
  MDnsClient? _client;

  Future<void> startDiscovery() async {
    _hosts.clear();
    _client = MDnsClient();
    await _client!.start();

    _client!
        .lookup<PtrResourceRecord>(
          ResourceRecordQuery.serverPointer(_serviceType),
        )
        .listen((PtrResourceRecord ptr) async {
      // Resolve SRV record (port + hostname)
      await for (final SrvResourceRecord srv in _client!.lookup<SrvResourceRecord>(
          ResourceRecordQuery.service(ptr.domainName))) {
        // Resolve A record (IP address)
        await for (final IPAddressResourceRecord ip in _client!.lookup<IPAddressResourceRecord>(
            ResourceRecordQuery.addressIPv4(srv.target))) {
          final host = DiscoveredHost(
            name:    ptr.domainName.split('.').first,
            address: ip.address.address,
            port:    srv.port,
          );
          if (!_hosts.any((h) => h.address == host.address)) {
            _hosts.add(host);
            _hostsController.add(List.unmodifiable(_hosts));
          }
        }
      }
    });
  }

  void stopDiscovery() {
    _client?.stop();
    _client = null;
  }

  void dispose() {
    stopDiscovery();
    _hostsController.close();
  }
}

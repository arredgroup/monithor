import 'package:flutter/material.dart';
import 'screens/discovery_screen.dart';

void main() {
  runApp(const MonithorApp());
}

class MonithorApp extends StatelessWidget {
  const MonithorApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Monithor',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        colorScheme: ColorScheme.fromSeed(
          seedColor: Colors.greenAccent,
          brightness: Brightness.dark,
        ),
        useMaterial3: true,
      ),
      home: const DiscoveryScreen(),
    );
  }
}

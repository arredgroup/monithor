class ChannelModel {
  final int id;
  final String name;
  double volume;   // 0.0 – 2.0
  double pan;      // -1.0 (left) to +1.0 (right)
  bool muted;
  double rmsLevel; // 0.0 – 1.0 (linear RMS, updated by RMS_UPDATE)

  ChannelModel({
    required this.id,
    required this.name,
    this.volume = 1.0,
    this.pan = 0.0,
    this.muted = false,
    this.rmsLevel = 0.0,
  });

  factory ChannelModel.fromJson(Map<String, dynamic> j) => ChannelModel(
        id:     j['id'] as int,
        name:   j['name'] as String,
        volume: (j['volume'] as num).toDouble(),
        pan:    (j['pan']    as num).toDouble(),
        muted:  j['muted']  as bool,
      );
}

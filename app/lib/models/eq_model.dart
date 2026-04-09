class EQBand {
  final int band;
  final double freq;
  double gainDb; // -20.0 to +20.0

  EQBand({required this.band, required this.freq, this.gainDb = 0.0});

  factory EQBand.fromJson(Map<String, dynamic> j) => EQBand(
        band:   j['band']    as int,
        freq:   (j['freq']   as num).toDouble(),
        gainDb: (j['gain_db'] as num).toDouble(),
      );
}

class CompressorModel {
  double threshold; // dB
  double ratio;
  double attack;    // ms
  double release;   // ms
  bool enabled;

  CompressorModel({
    this.threshold = -12.0,
    this.ratio     = 2.0,
    this.attack    = 5.0,
    this.release   = 80.0,
    this.enabled   = false,
  });

  factory CompressorModel.fromJson(Map<String, dynamic> j) => CompressorModel(
        threshold: (j['threshold'] as num).toDouble(),
        ratio:     (j['ratio']     as num).toDouble(),
        attack:    (j['attack']    as num).toDouble(),
        release:   (j['release']   as num).toDouble(),
        enabled:    j['enabled']   as bool,
      );

  Map<String, dynamic> toJson() => {
        'threshold': threshold,
        'ratio':     ratio,
        'attack':    attack,
        'release':   release,
        'enabled':   enabled,
      };
}

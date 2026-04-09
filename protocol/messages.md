# Monithor — Protocolo de Comunicación

## Puertos

| Servicio | Protocolo | Puerto |
|---|---|---|
| WebSocket control | TCP | 8765 |
| Audio RTP/UDP | UDP | dinámico (por cliente, en FULL_STATE) |
| mDNS/Bonjour | multicast | 5353 |

---

## Descubrimiento (mDNS)

El host anuncia el servicio `_monithor._tcp.local.` vía Bonjour.

**TXT record:**
```
port=8765
```

La app Flutter usa `multicast_dns` para resolver:
1. `PTR _monithor._tcp` → nombre del servicio
2. `SRV <nombre>` → hostname + puerto
3. `A <hostname>` → dirección IP

---

## Control WebSocket (JSON sobre TCP)

### Host → Cliente

#### FULL_STATE
Enviado inmediatamente al conectar. Contiene el estado completo del mix personal del cliente.

```json
{
  "type": "FULL_STATE",
  "stream_port": 9001,
  "bitrate_kbps": 192,
  "channels": [
    { "id": 0, "name": "Voz 1",    "volume": 1.0, "pan": 0.0, "muted": false },
    { "id": 1, "name": "Guitarra", "volume": 0.8, "pan": -0.3, "muted": false },
    { "id": 2, "name": "Bajo",     "volume": 0.9, "pan": 0.0,  "muted": false }
  ],
  "eq": [
    { "band": 0, "freq": 80,    "gain_db": 0.0 },
    { "band": 1, "freq": 250,   "gain_db": 0.0 },
    { "band": 2, "freq": 1000,  "gain_db": 0.0 },
    { "band": 3, "freq": 4000,  "gain_db": 0.0 },
    { "band": 4, "freq": 12000, "gain_db": 0.0 }
  ],
  "compressor": {
    "threshold": -12.0,
    "ratio": 2.0,
    "attack": 5.0,
    "release": 80.0,
    "enabled": false
  }
}
```

---

### Cliente → Host

#### SET_CHANNEL_VOLUME
```json
{ "cmd": "SET_CHANNEL_VOLUME", "channel": 2, "value": 0.75 }
```
- `channel`: índice del canal (0-based)
- `value`: 0.0 (silencio) – 2.0 (boost 6dB)

#### SET_CHANNEL_PAN
```json
{ "cmd": "SET_CHANNEL_PAN", "channel": 2, "value": -0.3 }
```
- `value`: -1.0 (izquierda) – +1.0 (derecha), 0.0 = centro

#### MUTE_CHANNEL
```json
{ "cmd": "MUTE_CHANNEL", "channel": 2, "muted": true }
```

#### SET_EQ_BAND
```json
{ "cmd": "SET_EQ_BAND", "band": 2, "gain_db": -4.5 }
```
- `band`: 0–4 (80Hz, 250Hz, 1kHz, 4kHz, 12kHz)
- `gain_db`: -20.0 – +20.0 dB

#### SET_COMPRESSOR
```json
{
  "cmd": "SET_COMPRESSOR",
  "threshold": -18.0,
  "ratio": 4.0,
  "attack": 10.0,
  "release": 100.0,
  "enabled": true
}
```
- `threshold`: -60.0 – 0.0 dB
- `ratio`: 1.0 – 20.0
- `attack`: 0.1 – 100.0 ms
- `release`: 10.0 – 500.0 ms

#### SET_STREAM_BITRATE
```json
{ "cmd": "SET_STREAM_BITRATE", "kbps": 128 }
```
- `kbps`: 90 – 192

---

## Audio Stream (RTP/UDP)

### Formato
- **Codec**: Opus (RFC 6716), modo CELT para baja latencia
- **Sample rate**: 48000 Hz
- **Canales**: Estéreo (2), interleaved
- **Frame size**: 480 samples = 10ms por paquete
- **Bitrate**: ajustable 90–192 kbps por cliente

### Estructura del paquete RTP (RFC 3550)

```
 0                   1                   2                   3
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|V=2|P|X|  CC   |M|     PT=96   |       Sequence Number          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                           Timestamp                            |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                             SSRC                               |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
|                    Opus payload (variable)                      |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
```

- **PT = 96**: Payload Type dinámico para Opus
- **Timestamp increment**: 480 por paquete (a 48kHz)
- **Unicast UDP**: un stream independiente por cliente

### Budget de red (worst case)
| Clientes | Bitrate max | Ancho de banda |
|---|---|---|
| 8 | 192 kbps | ~1.5 Mbps |
| 8 | 90 kbps  | ~720 kbps |
| 16 | 192 kbps | ~3.0 Mbps |

WiFi 802.11n (2.4GHz) ≥ 20Mbps práctico → cómodo para cualquier configuración.

---

## Notas de implementación

### Latencia end-to-end objetivo: <30ms
| Etapa | Tiempo |
|---|---|
| Buffer JUCE (256 samples @ 48kHz) | ~5.3ms |
| Procesamiento VST | ~1-3ms |
| Encoding Opus (10ms frames) | 10ms |
| Transmisión WiFi | ~2-5ms |
| Jitter buffer cliente | 10ms |
| Decoding Opus | <1ms |
| **Total** | **~29-34ms** |

### Arquitectura de threads
- **Audio thread** (real-time priority): captura → VST → mix matrix
- **Encoding threads** (high priority): un thread por cliente, Opus encode
- **WebSocket thread**: accept + per-client recv threads
- **UI thread** (main): JUCE message loop

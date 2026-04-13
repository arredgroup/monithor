# Monithor

Personal audio monitoring host for macOS with a Flutter-based Android client.
Designed for musicians and sound engineers who need an independent in-ear monitor mix on stage.

[![License: PolyForm NonCommercial 1.0.0](https://img.shields.io/badge/License-PolyForm_NC_1.0.0-blue.svg)](LICENSE)

## What it does

- **macOS host** (JUCE C++) — captures multi-channel audio from any Core Audio device, applies per-channel DSP (gain, EQ, compressor, VST3/AU plugins), and streams personal mixes to connected clients over RTP/WebSocket
- **Android client** (Flutter) — discovers the host via Bonjour, receives the personal mix stream, and lets musicians control their own volume, EQ, and compressor in real time
- **Out-of-process plugin scanning** — scans VST3 and Audio Unit plugins in isolated child processes so a crashing plugin cannot hang the host

## License

This project is released under the **PolyForm Noncommercial License 1.0.0**.

You are free to:
- View, study, and modify the source code
- Use the software for personal, educational, or research purposes

You are **not** permitted to:
- Sell this software or any derivative of it
- Include any part of this code in a paid or commercial product or service
- Use this software to generate revenue in any form

See the [LICENSE](LICENSE) file for the full terms.

Copyright (c) 2025 Christopher Arredondo

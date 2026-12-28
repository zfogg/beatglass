# Beatglass Musical Intelligence Benchmark Report

> Note: Automated CTest runs evaluate deterministic synthesized music fixtures
> (multi-instrument kick, snare, bass, pad, and arp progressions) so CI stays
> self-contained without copyrighted audio. Use `beatglass-cli --json <path>`
> to evaluate real annotated audio files or mixes.

## 1. Synthetic Annotated Music Corpus (12 Tracks)

| Track | Genre | True BPM | Est BPM | True Key | Est Key (Camelot) | Uncertainty | Chord Acc | Beat Phase MAE | Live Chord Delay (med) |
| --- | --- | ---: | ---: | --- | --- | --- | ---: | ---: | ---: |
| Night Drive | House | 124.0 | 125.0 | A minor (8A) | A minor (8A) | confident | 100.0% | 0.074 beats | 216 ms |
| Glasshouse | Deep House | 118.0 | 118.7 | E minor (9A) | E minor (9A) | confident | 98.7% | 0.058 beats | 214 ms |
| Velvet Dawn | Melodic Techno | 128.0 | 128.7 | D minor (7A) | D minor (7A) | confident | 99.3% | 0.057 beats | 226 ms |
| Solar Flare | EDM | 128.0 | 128.8 | C major (8B) | C major (8B) | confident | 100.0% | 0.064 beats | 209 ms |
| Pulse Drift | Techno | 140.0 | 140.8 | F# minor (11A) | F# minor (11A) | confident | 99.2% | 0.061 beats | 202 ms |
| Boom Bap City | Hip-Hop | 88.0 | 88.8 | C minor (5A) | C minor (5A) | confident | 100.0% | 0.077 beats | 211 ms |
| Liquid Rush | DnB | 174.0 | 172.3 | F minor (4A) | F minor (4A) | provisional | 99.3% | 0.149 beats | 214 ms |
| Golden Hour | Pop | 110.0 | 110.6 | G major (9B) | G major (9B) | confident | 100.0% | 0.053 beats | 192 ms |
| Submerged | Garage | 132.0 | 132.7 | G minor (6A) | G minor (6A) | confident | 100.0% | 0.059 beats | 211 ms |
| Prism Walk | Synthwave | 104.0 | 104.6 | F major (7B) | F major (7B) | confident | 98.9% | 0.056 beats | 225 ms |
| Neon Circuit | Trance | 138.0 | 139.1 | B minor (10A) | B minor (10A) | confident | 100.0% | 0.073 beats | 225 ms |
| Coastline | Indie Dance | 122.0 | 122.8 | Eb major (5B) | Eb major (5B) | confident | 100.0% | 0.061 beats | 212 ms |

### Corpus Summary

- **Tempo accuracy (±2.5%)**: 12/12 (100.0%)
- **Half/double-tempo error rate**: 0/12 (0.0%)
- **Exact key accuracy**: 12/12 (100.0%)
- **Camelot-compatible key accuracy (exact / relative / ±1)**: 12/12 (100.0%)
- **Mean chord accuracy**: 99.6%
- **Mean beat-phase MAE**: 0.070 beats
- **Live BPM settling time (median)**: 1.81 s
- **Live Key settling time (median)**: 0.60 s
- **Live chord-change delay (median / p95)**: 214 ms / 252 ms

## 2. Simulated DJ Transitions (Live Causal Pipeline)

| Scenario | Target BPM | Settled BPM | BPM Settle (sustained) | Target Key | Settled Key | Exact Key | Key Settle | Mid-Mix Uncertainty |
| --- | ---: | ---: | ---: | --- | --- | :---: | ---: | --- |
| Hard Cut (124 Am -> 128 C) | 128.0 | 128.5 | 1.90 s | C major (8B) | A minor (8A) | no | 0.00 s | n/a |
| Beatmatched Harmonic Fade (124 Am -> 124 Em) | 124.0 | 124.3 | 0.00 s | E minor (9A) | E minor (9A) | yes | 0.00 s | confident |
| Clashing Fade (128 C -> 124 F#) | 124.0 | 124.0 | 2.85 s | F# major (2B) | F# major (2B) | yes | 3.90 s | provisional |
| Tempo Ramp + Key Change (118 Em -> 128 Dm) | 128.0 | 128.4 | 2.36 s | D minor (7A) | D minor (7A) | yes | 2.22 s | provisional |
| Breakdown Silence -> Drop (124 Am) | 124.0 | 124.0 | 1.64 s | A minor (8A) | A minor (8A) | yes | 0.48 s | unknown |

## 3. Honest Uncertainty (Negative Controls)

| Control Signal | Key Label | Key Uncertainty | Tempo BPM | Tempo Uncertainty |
| --- | --- | --- | --- | --- |
| Pure Silence (4s) | Unknown | unknown | Unknown | unknown |
| Broadband White Noise (6s) | Unknown | unknown | Unknown | unknown |
| Percussion Only (126 BPM, no harmony) | Unknown | unknown | 126 | confident |

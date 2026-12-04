# Knife 12 — mixer and RTPC adapter

Prerequisite: [Knife 11 native CI](https://github.com/kevin781130-netizen/audio-studio/actions/runs/47290487202), both markers passed on Windows x64, SDK build 223.797 s.

Named buses are resolved per call through the existing engine. No extra mixer, gain cache, smoothing or DSP. Linear user gain accepts finite 0..1; no positive gain boost in this gate. The master control refers to the named root bus, not the separate engine-wide gain stage. Final gain is the native bus-calculated value after frame update (including authored gain, parent gain, ducking and local mute), not a peak meter or guaranteed effective output level. Trusted compiled bus definitions must use registered faders: the pinned SDK SetUserGain dereferences its gain fader. Malformed assets remain unsupported; no new parser is introduced.

RTPC values use each native asset's range, rejecting out-of-range and nonfinite inputs. Snapshots expose current (possibly smoothed) value, min, max and default. Reset uses native smoothing. No native handle escapes the adapter, and no handle is retained after bank unload. All calls stay on the existing owner thread.

Regression extends prior native markers with actual bus gain and mute, parent hierarchy gain, RTPC range/default/reset and native time-based smoothing, missing assets, wrong-thread rejection, unload and shutdown. CI requires all three markers. Hardware audio, clipping/latency, malformed assets, macOS and GUI remain unverified.

# Audio playback and resource lifetime

`AudioManager` is a static facade over one manager instance. `BaseApp` initializes it after `WindowManager`, because DirectSound setup uses the window handle, and finalizes audio before finalizing the window. It supports cached WAV data mixed by a worker thread and cached MIDI data played by `MidiPlayer` threads.

## WAV data and playback

The manager's output format is mono, 44,100 samples/second, signed 16-bit PCM. `addWavPlayer(key, bytes)` parses the RIFF/WAVE bytes, converts 8-bit samples to signed 16-bit, linearly resamples to the configured sample rate when needed, and rejects data that does not match the output format after conversion. The reader expects the usual fixed layout (a 16-byte format chunk followed directly by the data chunk); it is not a general RIFF chunk walker. Multichannel or otherwise mismatched formats are not mixed as-is.

Successful conversion is stored in `savedWavAudios` by key. Adding the same key again does nothing; it does not replace the cached sample data. `playWav(key, infinite, volume)` creates an active playback record referencing that cached PCM buffer and returns a nonzero playback ID. Empty or missing keys return `INVALID_ID` (zero). Multiple active records can play the same cached sound; each has its own cursor, loop flag, ID, and per-instance volume.

A background thread mixes active samples into a temporary stream, applies each instance's volume and then the global WAV volume, clamps the sum to signed 16-bit, and submits the result to DirectSound. Non-looping entries are removed after their sample data is exhausted; looping entries reset their cursor. `stopWav(id)` removes that playback instance. `setWavVolume` changes the global multiplier; callers should keep volume values in the documented 0-to-1 range.

The active playback records contain raw pointers into the cached WAV buffers. `remove(filter)` removes matching active WAV records before freeing their cached sample buffers. Preserve that order and key relationship when modifying cache cleanup. The implementation uses a mutex while the mixer processes the active list, but not every public list operation takes that lock; do not assume the facade is generally thread-safe.

## MIDI data and playback

`addMidiPlayer(key, bytes)` stores a copy of the MIDI byte data once per key. `playMidi(key, infinite)` creates a `MidiPlayer` for that key, starts its playback thread, stores it under an ID, and returns the ID; empty or missing keys return zero. `stopMidi(id)` stops playback but retains the player entry. `removeMidi(id)` erases it, causing its destructor to stop and join the worker thread.

`MidiPlayer` sends short MIDI messages through the Windows MIDI output API. The output device handle is shared by all instances and opened/closed using a static instance count. Playback is asynchronous; `stop` signals the worker, joins it, and resets the device so active notes are turned off. The current parser/playback implementation assumes a single track. Do not treat it as a general multi-track MIDI sequencer without extending the parser and scheduler.

`setMidiVolume` stores the global volume and forwards it to the shared MIDI device. The `MusicSpeed` field exists, but the only timing code that uses it is commented out; changing it currently does not alter playback speed.

## Keys, removal, and cleanup

WAV and MIDI use string keys. The `remove(filter)` function applies the predicate to MIDI player keys, MIDI data keys, and WAV data keys; for matching active MIDI players it erases the player (stopping it through destruction), and for WAV it removes active instances backed by the matching sample buffer before freeing the buffer. `getWavDuration(key)` derives duration from cached sample count and output sample rate, so callers should only request keys that were successfully added.

`Finalize` destroys the manager: it clears active WAV entries, deletes cached sample arrays, releases DirectSound objects, and signals/joins the WAV mixer thread. MIDI players are held by shared pointers in the manager and their destructors stop/join their threads as the player map is destroyed. Keep finalization after all application logic has stopped issuing audio calls.

## Debugging notes

- Confirm `AudioManager::Initialize` ran and the key is present before playback; `playWav`/`playMidi` log a warning and return zero for a missing key.
- Verify the expected key string, not only the archive filename; the game asset layer resolves names before calling this API.
- For WAV conversion failures, inspect the format tag, channel count, bit depth, sample rate, and the file's chunk layout.
- If playback cuts out during cleanup, check whether a key filter removes the active player or sample data.
- In the game, debug-build suppression of selected sound calls is implemented in `MyClaw`/`UIAnimation`, not as a general `AudioManager` rule. See the [asset and audio flow guide](../../docs/assets-and-audio-pipeline.md).

## Related code

- `AudioManager.h/.cpp`: singleton, PCM conversion, WAV cache/mixer, MIDI cache, IDs, and volume.
- `MidiPlayer.h/.cpp`: asynchronous MIDI event parsing and Windows MIDI output.
- `BaseApp.cpp`: service initialization and finalization order.
- `MyClaw/AssetsManagers/AssetsManager.*`: archive keys, level audio loading, and game-facing facade.

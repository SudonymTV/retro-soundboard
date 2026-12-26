# Changelog

## v2.7.1
- Sounds and music of others no longer get louder and louder for everyone who has Retro Soundboard installed: it switches
  TeamSpeak's *Automatic voice volume leveling* off while it runs (can be turned off under **Audio**)
- Fixed: the *others* volume slider hardly made sounds quieter (8 dB at most), now it goes all the way down to silence
- Fixed: very loud songs stayed too loud for the others when your own voice is quiet
- Author, description and website in the plugin installer are up to date

## v2.7.0
- All sounds and Spotify are sent at one constant level. It is matched to your voice once and remembered, talking loudly
  before a sound no longer changes it
- Quiet parts of a song are evened out faster than the listeners' TeamSpeak can turn them up, loud parts are turned down
  before they are heard
- Loudness is measured the way the ear hears it, and exactly for what is sent (mono)
- Quieter while I talk: stronger by default (-82 % instead of -65 %, own settings are kept), also works in loud rooms

## v2.6.1
- The project moved to `SudonymTV/retro-soundboard`, the updater knows the new address

## v2.6.0
- Own volume slider for how loud the others hear Spotify

## v2.5.0
- Level meter with the last 10 seconds and a clipping warning
- Fixed: loud crack when a sound suddenly gets very loud

## v2.4.0
- Send Spotify to the channel, with a button in the header and a hotkey
- The updater asks, closes TeamSpeak and then opens the installer

## v2.3.2
- Fixed: sounds got louder after loud talking or after quiet parts

## v2.3.1
- Automatic gain control is always switched off while a sound plays
- Levels are written to the TeamSpeak log

## v2.3.0
- German and English, German by default
- Fixed: squashed buttons under *Configurations*
- Fixed: the window for setting a hotkey stayed in the background

## v2.2.0
- Update checker and installer
- Steady volume for listeners, quieter while you talk, loudness, fades, loop, queue, quick search
- Now playing bar, shareable boards, trimming in the waveform

## v2.1.2
- Window for all soundboard hotkeys

## v2.1.1
- More hotkeys: replay last, random sound, next/previous configuration and more
- Fixed: sounds got louder and louder, first words after a sound were too loud

## v2.1.0
- Retrowave look
- Much faster YouTube search and playback

## v2.0.0 - v2.0.2
- First releases as Retro Soundboard, with YouTube integration

Older versions: see [RP Soundboard](https://github.com/MGraefe/RP-Soundboard/releases).

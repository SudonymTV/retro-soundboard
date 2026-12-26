// src/samples.h
//----------------------------------
// RP Soundboard Source Code
// Copyright (c) 2015 Marius Graefe
// All rights reserved
// Contact: rp_soundboard@mgraefe.de
//----------------------------------
// Retro Soundboard: fades, loop, queue, ducking, position/seek

#pragma once

#include <QObject>

#include "LevelTap.h"
#include "LiveMixer.h"
#include "PilotTone.h"
#include "SampleBuffer.h"
#include "SampleProducerThread.h"
#include "SoundInfo.h"
#include "SteadyLevel.h"
#include "peakmeter.h"

#include <mutex>
#include <atomic>
#include <deque>
#include <algorithm>
#include <cmath>

class InputFile;
class QTimer;


class Sampler : public QObject
{
	Q_OBJECT

  public:
	enum state_e
	{
		eSILENT = 0,
		ePLAYING,
		ePAUSED,
		ePLAYING_PREVIEW,
	};

	static constexpr int kSampleRate = 48000;

  public:
	Sampler();
	~Sampler();
	void init();
	void shutdown();
	/** sending: TeamSpeak sends this block to the others anyway (the user talks) */
	int fetchInputSamples(short* samples, int count, int channels, bool sending, bool* finished);
	int fetchOutputSamples(
		short* samples, int count, int channels, const unsigned int* channelSpeakerArray, unsigned int* channelFillMask
	);

	/** extraDb: additional gain in amplitude decibel (loudness normalization) */
	bool playFile(const SoundInfo& sound, double extraDb = 0.0);
	bool playPreview(const SoundInfo& sound, double extraDb = 0.0);

	/** Stops right away (also clears the queue) */
	void stopPlayback();
	/** Fades out (if fading is enabled), then stops. Pressing it again while fading stops right away. */
	void stopPlaybackFaded();

	void setVolumeLocal(int vol);
	void setVolumeRemote(int vol);
	void setLocalPlayback(bool enabled);
	void setMuteMyself(bool enabled);
	void pausePlayback();
	void unpausePlayback();
	inline state_e getState() const
	{
		return m_state;
	}

	/* Queue: sounds that play after the current one, gapless */
	void enqueue(const SoundInfo& sound, double extraDb = 0.0);
	void clearQueue();
	int queueSize() const;
	QString nextInQueueTitle() const;

	/* Loop the current sound */
	void setLoop(bool loop);
	bool loop() const
	{
		return m_loop;
	}

	/* Position inside the current sound (after cropping), in seconds */
	double position() const;
	double duration() const;
	bool seek(double seconds);
	SoundInfo currentSound() const;

	/* Make the sound quieter while the user talks */
	void setDucking(bool enabled, int duckToPercent);
	/** 1.0 = not ducked */
	float duckGain() const
	{
		return m_duckGain;
	}

	/** Remembered level from the last time (see onVoiceLevelChanged) */
	void setVoiceLevel(float db);

	/** Send the sound at a steady level matched to the user's voice (TeamSpeak 3.5+ evens out every
	 *  incoming voice on the listener side, so a quiet sound slowly gets louder there) */
	void setSteadyLevel(bool enabled)
	{
		m_levelEnabled = enabled;
	}

	/** The soundboard is about to be used: the pilot tone has to run some seconds before the first sound */
	void prepareListeners()
	{
		m_pilotRequested = true;
	}

	/** Fade out length when stopping, 0 = cut */
	void setFadeOutMs(int ms)
	{
		m_fadeOutMs = ms;
	}

	/** Running stream (Spotify) that is mixed in next to the sounds */
	LiveMixer& live()
	{
		return m_live;
	}

	/** Everything that is handed to TeamSpeak: voice, sounds and stream */
	LevelTap& levelTap()
	{
		return m_levelTap;
	}
	/** Does TeamSpeak send right now? (voice activation / push to talk) */
	void setTransmitting(bool transmitting)
	{
		m_transmitting = transmitting;
	}
	bool transmitting() const
	{
		return m_transmitting;
	}

	static QString titleOf(const SoundInfo& sound);

  signals:
	void onStartPlaying(bool preview, QString filename);
	void onStopPlaying();
	void onPausePlaying();
	void onUnpausePlaying();
	void queueChanged();
	void loopChanged(bool loop);
	/** The level everything is sent at was adjusted to the user's voice */
	void voiceLevelChanged(double db);

  private:
	struct Envelope
	{
		float gain = 1.0f;
		float target = 1.0f;
		float step = 0.0f; // per sample

		void set(float from, float to, int samples)
		{
			gain = from;
			target = to;
			step = samples > 0 ? std::abs(to - from) / float(samples) : 1.0f;
		}
		void jump(float to)
		{
			gain = target = to;
		}
		inline float next()
		{
			if (gain < target)
				gain = std::min(target, gain + step);
			else if (gain > target)
				gain = std::max(target, gain - step);
			return gain;
		}
		bool silent() const
		{
			return gain <= 0.0f && target <= 0.0f;
		}
	};

	struct Queued
	{
		SoundInfo sound;
		double extraDb;
	};

	void maintain();
	void stopSoundInternal();
	bool playSoundInternal(const SoundInfo& sound, bool preview, double extraDb);
	InputFile* openFile(const SoundInfo& sound, double offsetSeconds) const;
	void startEnvelopes(const SoundInfo& sound);
	void setVolumeDb(double decibel);
	int fetchSamples(
		SampleBuffer& sb, PeakMeter& pm, Envelope& env, float duckFrom, float duckTo, short* samples, int count,
		int channels, bool eraseConsumed, int ciLeft, int ciRight, bool overLeft, bool overRight
	);
	void detectVoice(const short* samples, int count, int channels);
	void updateLevel(int count, bool mono);
	void lockLevel();
	int findChannelId(unsigned int channel, const unsigned int* channelSpeakerArray, int count);
	inline short scale(int val) const
	{
		return (short)((val * m_volumeDivider) >> volumeScaleExp);
	}

  private:
	SampleBuffer m_sbCapture;
	SampleBuffer m_sbPlayback;
	SampleProducerThread m_sampleProducerThread;
	InputFile* m_inputFile;
	PeakMeter m_peakMeterCapture;
	PeakMeter m_peakMeterPlayback;
	int m_volumeDivider;
	float m_volumeFactor;
	static const int volumeScaleExp = 12;
	double m_globalDbSettingLocal;
	double m_globalDbSettingRemote;
	double m_soundDbSetting;
	mutable std::mutex m_mutex;
	std::atomic<state_e> m_state;
	bool m_localPlayback;
	bool m_muteMyself;

	// current sound
	SoundInfo m_current;
	double m_currentExtraDb = 0.0;
	std::atomic<int64_t> m_playedSamples{0};
	int64_t m_totalSamples = 0;
	std::atomic<bool> m_loop{false};
	int m_loopRounds = 0;
	std::deque<Queued> m_queue;

	// fades
	Envelope m_envCapture;
	Envelope m_envPlayback;
	std::atomic<bool> m_fadingOut{false};
	std::atomic<int> m_fadeOutMs{350};

	// ducking
	std::atomic<bool> m_duckEnabled{false};
	std::atomic<float> m_duckTo{0.35f};
	std::atomic<float> m_duckGain{1.0f};
	float m_duckGainPlaybackLast = 1.0f;
	float m_noiseFloorDb = -60.0f;
	int m_duckHoldSamples = 0;

	// steady level for listeners
	std::atomic<bool> m_levelEnabled{true};
	SteadyLevel m_steady{-40.0f, 24.0f, -65.0f};
	int m_measuredAhead = 0; // frames in the capture buffer that are measured already
	float m_levelDb = 0.0f; // correction applied to the sound sent to the channel
	float m_levelDbLast = 0.0f;
	LoudnessFilter m_micFilter;
	float m_speechDb = -24.0f; // loudness of the user's voice, average over a long time
	double m_speechSeconds = 0.0; // how much of it was heard
	// Everything is sent at this level. It only changes between sounds and only if the voice is clearly different.
	std::atomic<float> m_sendDb{-24.0f};
	bool m_sendDbKnown = false;
	std::atomic<bool> m_sendDbChanged{false};
	bool m_liveWasActive = false;
	int m_levelLogTicks = 0;
	std::atomic<float> m_remoteSliderTarget{1.0f}; // "others" slider as a factor when steady level is on
	float m_remoteSlider = 1.0f; // follows the target smoothly

	LiveMixer m_live;
	LevelTap m_levelTap;
	PilotTone m_pilot;
	std::atomic<bool> m_pilotRequested{false};
	int64_t m_pilotSamples = 0; // how long it stays on after the last use
	std::atomic<bool> m_transmitting{false};
	float m_micDb = -120.0f; // level of the last microphone block
	float m_liveDuck = 1.0f;

	QTimer* m_maintainTimer = nullptr;
};

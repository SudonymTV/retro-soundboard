// src/SteadyLevel.h
// Retro Soundboard: keeps sounds and music at one constant loudness

#pragma once

#include <algorithm>
#include <cmath>

/** Loudness as the ear hears it (K weighting, ITU-R BS.1770, 48 kHz): bass counts less than speech frequencies */
class LoudnessFilter
{
  public:
	inline double process(double x)
	{
		const double y = 1.53512485958697 * x + m_a1;
		m_a1 = -2.69169618940638 * x + 1.69065929318241 * y + m_a2;
		m_a2 = 1.19839281085285 * x - 0.73248077421585 * y;
		const double z = y + m_b1;
		m_b1 = -2.0 * y + 1.99004745483398 * z + m_b2;
		m_b2 = y - 0.99007225036621 * z;
		return z;
	}

  private:
	double m_a1 = 0.0, m_a2 = 0.0, m_b1 = 0.0, m_b2 = 0.0;
};


/** Works out the gain that brings a signal to a fixed loudness and keeps it there.
 *
 *  The automatic volume of the listeners' TeamSpeak turns up everything that gets quieter for a second or two, and the
 *  next loud part is then far too loud. So quiet parts have to be evened out here, faster than it happens there. */
class SteadyLevel
{
  public:
	static constexpr double kSampleRate = 48000.0;

	/** maxGainDb: never turn up more than this. silenceDb: below this the signal counts as silent. */
	SteadyLevel(float minGainDb, float maxGainDb, float silenceDb) :
		m_minGainDb(minGainDb),
		m_maxGainDb(maxGainDb),
		m_silenceDb(silenceDb)
	{
	}

	/** New sound: the next block sets the gain at once */
	void reset()
	{
		m_filter[0] = m_filter[1] = LoudnessFilter();
		m_fast = m_short = -1.0;
		m_long = 0.0;
		m_heard = 0.0;
	}

	/** Loudness (mean square, full scale = 1) of stereo samples. scale: factor to full scale.
	 *  mono: they are sent mixed down, songs with wide stereo lose several dB by that */
	template <typename T>
	double measure(const T* samples, int frames, double scale, bool mono)
	{
		if (mono)
		{
			double sum = 0.0;
			for (int i = 0; i < frames; i++)
			{
				const double v =
					m_filter[0].process((double(samples[i * 2]) + double(samples[i * 2 + 1])) * 0.5 * scale);
				sum += v * v;
			}
			return frames > 0 ? sum / double(frames) : 0.0;
		}
		double sum = 0.0;
		for (int i = 0; i < frames; i++)
			for (int c = 0; c < 2; c++)
			{
				const double v = m_filter[c].process(double(samples[i * 2 + c]) * scale);
				sum += v * v;
			}
		return frames > 0 ? sum / (double(frames) * 2.0) : 0.0;
	}

	/** Feeds one block, returns the gain in dB to use at its end */
	float update(double meanSquare, int frames, float targetDb)
	{
		const double seconds = double(frames) / kSampleRate;
		if (toDb(meanSquare) < m_silenceDb && m_short < 0.0)
			return m_gainDb; // silence at the start
		const bool first = m_heard <= 0.0;
		if (m_short < 0.0)
			m_fast = m_short = meanSquare;
		m_fast += (meanSquare - m_fast) * smooth(seconds, 0.05);
		m_short += (meanSquare - m_short) * smooth(seconds, 0.3);
		// a sudden loud part counts right away
		const double loudDb = std::max(toDb(m_short), toDb(m_fast) - 2.0);

		const double longDb = toDb(m_long);
		if (loudDb < m_silenceDb || (!first && loudDb < longDb - kPauseDb))
			return m_gainDb; // pause or fade out: keep the gain, don't pull up noise

		m_heard += seconds;
		m_long += (m_short - m_long) * std::min(1.0, seconds / std::min(m_heard, 20.0));

		// quiet parts are turned up, but only so far that the character of the song stays
		double desired = std::min(targetDb - loudDb, targetDb - toDb(m_long) + kMaxLiftDb);
		desired = std::max(double(m_minGainDb), std::min(double(m_maxGainDb), desired));
		if (first)
			m_gainDb = float(desired);
		else
			m_gainDb += float((desired - m_gainDb) * smooth(seconds, desired < m_gainDb ? 0.05 : 0.3));
		return m_gainDb;
	}

	float gainDb() const
	{
		return m_gainDb;
	}

	/** Loudness of the signal before the correction */
	double loudnessDb() const
	{
		return toDb(m_short);
	}

	static double toDb(double meanSquare)
	{
		return 10.0 * std::log10(std::max(meanSquare, 1e-14));
	}

  private:
	static double smooth(double seconds, double tau)
	{
		return 1.0 - std::exp(-seconds / tau);
	}

	static constexpr double kPauseDb = 22.0;
	static constexpr double kMaxLiftDb = 14.0;

	const float m_minGainDb;
	const float m_maxGainDb;
	const float m_silenceDb;
	LoudnessFilter m_filter[2];
	double m_fast = -1.0;
	double m_short = -1.0;
	double m_long = 0.0;
	double m_heard = 0.0; // seconds of sound so far
	float m_gainDb = 0.0f;
};

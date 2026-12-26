// src/PilotTone.h
// Retro Soundboard: keeps the listeners' TeamSpeak from turning sounds up

#pragma once

#include <algorithm>
#include <cmath>

/** Very quiet, low tone under everything that is sent while the soundboard is in use.
 *
 *  Since 3.5 the listeners' TeamSpeak turns up everything that sounds like a voice, also singing, as long as nobody
 *  talks. It never raises the background noise above about -50 dBFS though: with a constant background at that level the
 *  gain stays at 0 dB. The background is the quietest 10 ms of the last seconds, so the tone must not have gaps, and it
 *  has to be there some seconds before the first sound. */
class PilotTone
{
  public:
	static constexpr double kSampleRate = 48000.0;
	static constexpr double kFrequency = 150.0; // whole half waves in 10 ms: every block has the same level
	static constexpr double kLevelDb = -46.0; // some reserve for the codec

	void mix(short* samples, int count, int channels)
	{
		const double step = 2.0 * 3.14159265358979323846 * kFrequency / kSampleRate;
		const double amplitude = 32768.0 * std::sqrt(2.0) * std::pow(10.0, kLevelDb / 20.0);
		for (int i = 0; i < count; i++)
		{
			const int tone = int(std::lround(amplitude * std::sin(m_phase)));
			m_phase += step;
			for (int c = 0; c < channels; c++)
			{
				short& s = samples[i * channels + c];
				s = short(std::max(-32768, std::min(32767, int(s) + tone)));
			}
		}
		m_phase = std::fmod(m_phase, 2.0 * 3.14159265358979323846);
	}

  private:
	double m_phase = 0.0;
};

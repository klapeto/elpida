// TEST-ONLY candidate (round 4, double precision): satellite pass prediction with SGP4.
// The CelesTrak "active" catalogue (TLE, 2026-12-22) is parsed and initialised at Prepare (sgp4init, not timed).
// One iteration: for every satellite, positions over a 10-minute window at 1-minute steps from a fixed time
// (2026-12-22 18:00 UTC), each turned into azimuth/elevation for an observer in Cambridge (UK), as a tracker's
// pass search does. Vallado's SGP4 (python-sgp4's copy, unchanged), WGS-72, improved mode.
#include "Workload.hpp"

#include "libs/sgp4/SGP4.h"

#include <cmath>
#include <cstdint>
#include <cstring>

namespace Elpida::Benchmarks::Candidates4
{
	namespace
	{
		constexpr int Steps = 10;

		class Sgp4Pass final : public Workload
		{
		public:
			Sgp4Pass()
			{
				const auto text = ReadInput("active.tle");
				std::string s(text.begin(), text.end());
				std::vector<std::string> lines;
				std::size_t pos = 0;
				while (pos < s.size())
				{
					auto e = s.find('\n', pos);
					if (e == std::string::npos) e = s.size();
					std::string line = s.substr(pos, e - pos);
					if (!line.empty() && line.back() == '\r') line.pop_back();
					lines.push_back(line);
					pos = e + 1;
				}
				for (std::size_t i = 0; i + 1 < lines.size(); ++i)
				{
					if (lines[i].size() < 69 || lines[i][0] != '1' || lines[i + 1].size() < 69 || lines[i + 1][0] != '2') continue;
					char l1[130], l2[130];
					std::strncpy(l1, lines[i].c_str(), 129); l1[129] = 0;
					std::strncpy(l2, lines[i + 1].c_str(), 129); l2[129] = 0;
					elsetrec rec{};
					double startmfe, stopmfe, deltamin;
					SGP4Funcs::twoline2rv(l1, l2, 'c', 'e', 'i', wgs72, startmfe, stopmfe, deltamin, rec);
					if (rec.error == 0) _sats.push_back(rec);
					++i;
				}
				if (_sats.empty()) throw ElpidaException("SGP4: no satellites");

				double jd, jdF;
				SGP4Funcs::jday_SGP4(2026, 12, 22, 18, 0, 0.0, jd, jdF);
				_jd0 = jd + jdF;
				_startMin.resize(_sats.size());
				for (std::size_t i = 0; i < _sats.size(); ++i)
					_startMin[i] = ((jd - _sats[i].jdsatepoch) + (jdF - _sats[i].jdsatepochF)) * 1440.0;

				// Observer: Cambridge (UK), 52.2 N 0.12 E, 20 m, on the WGS-72 ellipsoid
				const double lat = 52.2 * Deg, lon = 0.12 * Deg, h = 0.020;
				const double re = 6378.135, f = 1.0 / 298.26, e2 = f * (2.0 - f);
				const double n = re / std::sqrt(1.0 - e2 * std::sin(lat) * std::sin(lat));
				_site[0] = (n + h) * std::cos(lat) * std::cos(lon);
				_site[1] = (n + h) * std::cos(lat) * std::sin(lon);
				_site[2] = (n * (1.0 - e2) + h) * std::sin(lat);
				_sinLat = std::sin(lat); _cosLat = std::cos(lat);
				_sinLon = std::sin(lon); _cosLon = std::cos(lon);
				for (int k = 0; k < Steps; ++k)
				{
					const double g = SGP4Funcs::gstime_SGP4(_jd0 + k / 1440.0);
					_sinG[k] = std::sin(g); _cosG[k] = std::cos(g);
				}

				Iterate();
				std::fprintf(stderr, "SGP4: %zu satellites, %ld propagations failed, %ld visible positions, hash %016llx\n",
						_sats.size(), _failed, _visible, static_cast<unsigned long long>(_hash));
			}

			void Iterate() override
			{
				long failed = 0, visible = 0;
				double sum = 0.0;
				for (std::size_t i = 0; i < _sats.size(); ++i)
				{
					elsetrec& sat = _sats[i];
					for (int k = 0; k < Steps; ++k)
					{
						double r[3], v[3];
						if (!SGP4Funcs::sgp4(sat, _startMin[i] + k, r, v))
						{
							++failed;
							break;
						}
						// TEME -> Earth-fixed (GMST rotation), range from the site, then topocentric south-east-zenith
						const double x = _cosG[k] * r[0] + _sinG[k] * r[1] - _site[0];
						const double y = -_sinG[k] * r[0] + _cosG[k] * r[1] - _site[1];
						const double z = r[2] - _site[2];
						const double south = _sinLat * _cosLon * x + _sinLat * _sinLon * y - _cosLat * z;
						const double east = -_sinLon * x + _cosLon * y;
						const double zen = _cosLat * _cosLon * x + _cosLat * _sinLon * y + _sinLat * z;
						const double range = std::sqrt(x * x + y * y + z * z);
						const double el = std::asin(zen / range);
						if (el > 0.0)
						{
							const double az = std::atan2(east, -south);
							++visible;
							sum += az + el;
						}
					}
				}
				std::uint64_t bits;
				std::memcpy(&bits, &sum, sizeof bits);
				_hash = bits ^ (static_cast<std::uint64_t>(visible) << 32) ^ static_cast<std::uint64_t>(failed);
				_failed = failed;
				_visible = visible;
			}

			std::size_t Amount() const override { return _sats.size() * Steps; }

		private:
			static constexpr double Deg = 3.14159265358979323846 / 180.0;
			std::vector<elsetrec> _sats;
			std::vector<double> _startMin;
			double _jd0 = 0;
			double _site[3]{};
			double _sinLat = 0, _cosLat = 0, _sinLon = 0, _cosLon = 0;
			double _sinG[Steps]{}, _cosG[Steps]{};
			long _failed = 0, _visible = 0;
			std::uint64_t _hash = 0;
		};
	}

	std::unique_ptr<Workload> MakeSgp4Pass() { return std::make_unique<Sgp4Pass>(); }
}

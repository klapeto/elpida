/*
 *  Copyright (c) 2024-2026  Ioannis Panagiotopoulos
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */


#ifndef ELPIDA_BENCHMARKBASESCORES_HPP
#define ELPIDA_BENCHMARKBASESCORES_HPP

#include <unordered_map>
#include <string>
#include <memory>

#include "FullBenchmarkInstances/AESDecryption.hpp"
#include "FullBenchmarkInstances/AESEncryption.hpp"
#include "FullBenchmarkInstances/Base64Decode.hpp"
#include "FullBenchmarkInstances/Base64Encode.hpp"
#include "FullBenchmarkInstances/CppCompilation.hpp"
#include "FullBenchmarkInstances/FFT.hpp"
#include "FullBenchmarkInstances/MatrixInverse.hpp"
#include "FullBenchmarkInstances/MatrixMultiplication.hpp"
#include "FullBenchmarkInstances/NBody.hpp"
#include "FullBenchmarkInstances/JsonParsing.hpp"
#include "FullBenchmarkInstances/Regex.hpp"
#include "FullBenchmarkInstances/RSADecryption.hpp"
#include "FullBenchmarkInstances/RSAEncryption.hpp"
#include "FullBenchmarkInstances/SvgRasterization.hpp"
#include "FullBenchmarkInstances/TiledRayTracing.hpp"
#include "FullBenchmarkInstances/XmlParsing.hpp"
#include "FullBenchmarkInstances/ZlibCompression.hpp"
#include "FullBenchmarkInstances/ZlibDecompression.hpp"

namespace Elpida::Application
{
    class BenchmarkData
    {
    public:
        using GeneratorSignature = std::unique_ptr<FullBenchmarkInstance>(
            const std::string& singleThreadUuid,
            Score singleThreadBaseScore,
            const std::string& multiThreadUuid,
            Score multiThreadBaseScore,
            const BenchmarkModel& benchmarkModel,
            const TimingModel& timingModel,
            const TopologyModel& topologyModel,
            const MemoryInfoModel& memoryInfoModel,
            const BenchmarkRunConfigurationModel& runConfigurationModel,
            BenchmarkExecutionService& benchmarkExecutionService,
            bool multiThread);

        template <typename T>
        static std::unique_ptr<FullBenchmarkInstance> Generate(
            const std::string& singleThreadUuid,
            Score singleThreadBaseScore,
            const std::string& multiThreadUuid,
            Score multiThreadBaseScore,
            const BenchmarkModel& benchmarkModel,
            const TimingModel& timingModel,
            const TopologyModel& topologyModel,
            const MemoryInfoModel& memoryInfoModel,
            const BenchmarkRunConfigurationModel& runConfigurationModel,
            BenchmarkExecutionService& benchmarkExecutionService,
            bool multiThread)
        {
            if (multiThread)
            {
                return std::make_unique<T>(multiThreadUuid,
                                           multiThreadBaseScore,
                                           true,
                                           benchmarkModel,
                                           timingModel,
                                           topologyModel,
                                           memoryInfoModel,
                                           runConfigurationModel,
                                           benchmarkExecutionService);
            }
            else
            {
                return std::make_unique<T>(singleThreadUuid,
                                           singleThreadBaseScore,
                                           false,
                                           benchmarkModel,
                                           timingModel,
                                           topologyModel,
                                           memoryInfoModel,
                                           runConfigurationModel,
                                           benchmarkExecutionService);
            }
        }

        struct GeneratorData
        {
            std::string singleThreadUuid;
            Score singleThreadBaseScore;
            std::string multiThreadUuid;
            Score multiThreadBaseScore;
            GeneratorSignature* generator;
            std::size_t multiThreadOrder; // 0: single-thread only; else its place in the multi-thread block
            bool loaded;
        };

        static std::unordered_map<std::string, GeneratorData> GetData()
        {
            return
            {
                {
                    "AES Decryption",
                    {
                        "9a44b227-39b1-41d6-b8fc-18243d9c9744",
                        117027911.234804,
                        "eb8aa408-5d7f-4d8e-8a37-e57edc011c63",
                        1214261300.317479,
                        Generate<AESDecryption>,
                        0,
                        false
                    }
                },
                {
                    "AES Encryption",
                    {
                        "59248a7c-5d7f-4f1e-b01f-3c3cbe2e7437",
                        118217889.559296,
                        "9e2fb41c-146f-4725-8ca0-1e19503b03c7",
                        1203324573.965304,
                        Generate<AESEncryption>,
                        0,
                        false
                    }
                },
                {
                    "Base64 Decode",
                    {
                        "0a48078b-b924-43a9-97d9-6a9fcb2ebb45",
                        1866074663.613122,
                        "060af447-f649-4a5b-b60a-0579616cada0",
                        18754556201.089821,
                        Generate<Base64Decode>,
                        0,
                        false
                    }
                },
                {
                    "Base64 Encode",
                    {
                        "b793d108-7603-4aa7-b2ae-4c2f8eba98a7",
                        1601034843.106704,
                        "00a8b5a5-eb3e-45b5-bced-f90895103f7d",
                        16098936983.402740,
                        Generate<Base64Encode>,
                        0,
                        false
                    }
                },
                {
                    "C++ Compilation",
                    {
                        "a60442f2-1bc7-4df6-9d83-18dcda067b51",
                        2.601786,
                        "b7c330be-90ba-4ac5-a84f-03cd8c77fd85",
                        32.830119,
                        Generate<CppCompilation>,
                        1,
                        false
                    }
                },
                {
                    "FFT calculation in place",
                    {
                        "a8946ba5-049f-4626-9b1a-d5d31211cea1",
                        44938614.405448,
                        "554f2321-95df-43c0-af46-90554e26c8cd",
                        565032744.989430,
                        Generate<FFT>,
                        0,
                        false
                    }
                },
                {
                    "Json Parsing",
                    {
                        "cc53b078-75aa-41c0-8885-b381bc1a4bda",
                        105383651.434769,
                        "35f22cbc-16e7-4c35-aebf-029dac328e46",
                        1150522879.996039,
                        Generate<JsonParsing>,
                        0,
                        false
                    }
                },
                {
                    "Matrix inverse (4x4)",
                    {
                        "7930adf1-fd99-420a-9a39-b4e147f1bdf2",
                        647970433.398136,
                        "3faca5e9-d9ac-47a5-a8d4-c331666c6e6a",
                        6433452494.195914,
                        Generate<MatrixInverse>,
                        0,
                        false
                    }
                },
                {
                    "Matrix multiplication (32x32)",
                    {
                        "56834364-d449-4d3e-bc50-197c697c6c6f",
                        441564979.578027,
                        "a28c475e-4541-4dcb-80d4-14583c325a7c",
                        5776083762.865887,
                        Generate<MatrixMultiplication>,
                        0,
                        false
                    }
                },
                {
                    "NBody Simulation",
                    {
                        "9196f126-391f-452b-9ca0-0dd39d7f70ae",
                        84958888.948811,
                        "6b01f47a-4f41-4f13-96e9-836baf6bed90",
                        962002688.927547,
                        Generate<NBody>,
                        0,
                        false
                    }
                },
                {
                    "Tiled 3D Ray Tracing",
                    {
                        "741299ed-4ef4-4f5b-b42a-9409ed533d6a",
                        3274000.000000,
                        "5d3aea23-bb93-4138-be86-ce77e68f2578",
                        38300000.000000,
                        Generate<TiledRayTracing>,
                        2,
                        false
                    }
                },
                {
                    "Regex (Boost)",
                    {
                        "bd0d8849-b988-40ac-9961-5e3528327da3",
                        123211861.516910,
                        "142291f8-3c83-4f1b-ab02-ad1914e08885",
                        1295960755.766355,
                        Generate<Regex>,
                        0,
                        false
                    }
                },
                {
                    "RSA Decryption",
                    {
                        "4a4e3a1d-df8b-48d8-8a86-b49fafea79fc",
                        14686.236007,
                        "bae420c9-3297-456c-bbc2-6b884af15bb7",
                        177619.777316,
                        Generate<RSADecryption>,
                        0,
                        false
                    }
                },
                {
                    "RSA Encryption",
                    {
                        "32e5628d-aa9a-4ddc-84d0-17779647e22b",
                        501102.492521,
                        "021876da-05b4-4408-8d9a-7637035927c2",
                        5998869.126241,
                        Generate<RSAEncryption>,
                        0,
                        false
                    }
                },
                {
                    "Svg Rasterization",
                    {
                        "e7ab603e-6c05-428b-9851-1e0a3729e022",
                        810877.075023,
                        "66087de6-f486-4d24-b58d-f90300458179",
                        8916886.016231,
                        Generate<SVGRasterization>,
                        0,
                        false
                    }
                },
                {
                    "XML Parsing",
                    {
                        "70b7048f-face-4976-b68a-d8cd1004ad33",
                        215204486.100918,
                        "2ac01731-f3de-4fb1-adfc-35937d009097",
                        2182565866.831201,
                        Generate<XmlParsing>,
                        0,
                        false
                    }
                },
                {
                    "Zlib compression",
                    {
                        "895ff7fd-257d-411f-a8a6-de547b0f6485",
                        34667461.263319,
                        "1b4532fd-14f0-41af-ab33-5e4e3803f79b",
                        468941201.789289,
                        Generate<ZlibCompression>,
                        0,
                        false
                    }
                },
                {
                    "Zlib decompression",
                    {
                        "d40517b1-b39f-4b82-8dc4-b440dd11da1b",
                        82403141.922845,
                        "39d94225-34aa-479b-b9cb-b6e104fb17b9",
                        960758077.135268,
                        Generate<ZlibDecompression>,
                        0,
                        false
                    }
                },
            };
        }
    };
}

#endif //ELPIDA_BENCHMARKBASESCORES_HPP

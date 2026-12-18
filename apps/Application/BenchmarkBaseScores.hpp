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

#include "FullBenchmarkInstances/CppCompilation.hpp"
#include "FullBenchmarkInstances/Sha256.hpp"
#include "FullBenchmarkInstances/AesGcm.hpp"
#include "FullBenchmarkInstances/EcdsaSign.hpp"
#include "FullBenchmarkInstances/PngDecoding.hpp"
#include "FullBenchmarkInstances/JpegDecoding.hpp"
#include "FullBenchmarkInstances/PhotoFilters.hpp"
#include "FullBenchmarkInstances/Spectrogram.hpp"
#include "FullBenchmarkInstances/PhysicsSimulation.hpp"
#include "FullBenchmarkInstances/RouteFinding.hpp"
#include "FullBenchmarkInstances/FlacDecoding.hpp"
#include "FullBenchmarkInstances/Sqlite.hpp"
#include "FullBenchmarkInstances/JavaScript.hpp"
#include "FullBenchmarkInstances/JsonParsing.hpp"
#include "FullBenchmarkInstances/Regex.hpp"
#include "FullBenchmarkInstances/TiledRayTracing.hpp"
#include "FullBenchmarkInstances/TiledSvgRasterization.hpp"
#include "FullBenchmarkInstances/ParallelZlibCompression.hpp"
#include "FullBenchmarkInstances/XmlParsing.hpp"
#include "FullBenchmarkInstances/ZlibDecompression.hpp"
#include "FullBenchmarkInstances/ChessSearch.hpp"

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
                    "C++ Compilation",
                    {
                        "a60442f2-1bc7-4df6-9d83-18dcda067b51",
                        2.601548,
                        "b7c330be-90ba-4ac5-a84f-03cd8c77fd85",
                        32.630578,
                        Generate<CppCompilation>,
                        1,
                        false
                    }
                },
                {
                    "Json Parsing",
                    {
                        "cc53b078-75aa-41c0-8885-b381bc1a4bda",
                        101565980.155943,
                        "35f22cbc-16e7-4c35-aebf-029dac328e46",
                        1406965548.0,
                        Generate<JsonParsing>,
                        0,
                        false
                    }
                },
                {
                    "Tiled 3D Ray Tracing",
                    {
                        "741299ed-4ef4-4f5b-b42a-9409ed533d6a",
                        3265450.596159,
                        "5d3aea23-bb93-4138-be86-ce77e68f2578",
                        38330319.114223,
                        Generate<TiledRayTracing>,
                        2,
                        false
                    }
                },
                {
                    "Regex (Boost)",
                    {
                        "bd0d8849-b988-40ac-9961-5e3528327da3",
                        122746068.517006,
                        "142291f8-3c83-4f1b-ab02-ad1914e08885",
                        1295960755.766355,
                        Generate<Regex>,
                        0,
                        false
                    }
                },
                {
                    "Tiled Svg Rasterization",
                    {
                        "22f1fcf8-96e8-4107-a3f2-14e6163a8dcb",
                        1333132.832904,
                        "59f90eb8-c475-4699-ad5d-de9304be44ea",
                        14622888.801382,
                        Generate<TiledSvgRasterization>,
                        3,
                        false
                    }
                },
                {
                    "XML Parsing",
                    {
                        "70b7048f-face-4976-b68a-d8cd1004ad33",
                        189328434.117005,
                        "2ac01731-f3de-4fb1-adfc-35937d009097",
                        2861467222.0,
                        Generate<XmlParsing>,
                        0,
                        false
                    }
                },
                {
                    "Parallel zlib compression",
                    {
                        "054e0cba-ef9d-4255-a55c-1d2b531b0b7c",
                        18096807.776514,
                        "61ce69fb-b760-4fb6-b476-a7f15ab30c7f",
                        249102792.967381,
                        Generate<ParallelZlibCompression>,
                        4,
                        false
                    }
                },
                {
                    "Zlib decompression",
                    {
                        "d40517b1-b39f-4b82-8dc4-b440dd11da1b",
                        73313999.061933,
                        "39d94225-34aa-479b-b9cb-b6e104fb17b9",
                        1265778921.0,
                        Generate<ZlibDecompression>,
                        0,
                        false
                    }
                },

                {
                    // Single-thread only, the multi-thread entry is unused
                    "SHA-256",
                    {
                        "1556cd49-b0d7-4f61-ae4a-e59e37fde4ab",
                        93417980.675251,
                        "93b2a79f-44e7-4151-8737-3093395b5df9",
                        0.0,
                        Generate<Sha256>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "AES-256-GCM",
                    {
                        "93355ee2-931f-42d9-aedc-9d595bfe6da2",
                        52492870.047770,
                        "7fb597c0-1d38-4521-a4e3-0f7845ad6555",
                        0.0,
                        Generate<AesGcm>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "ECDSA P-256 signing",
                    {
                        "97f2f16b-cb65-49d3-a8b9-a0283f78471a",
                        320.623417,
                        "602f6ba1-2c50-4a4c-9bbd-9d000a36df99",
                        0.0,
                        Generate<EcdsaSign>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "PNG decoding",
                    {
                        "1c47168c-33a7-4b74-a32c-d4436240c52b",
                        70951880.300865,
                        "b06f7660-0f0f-4317-a6f1-0eb7f34567d7",
                        0.0,
                        Generate<PngDecoding>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "JPEG decoding",
                    {
                        "0689ba9a-e8f7-4717-96e5-f9430c6d5f16",
                        23794351.414194,
                        "65290bbe-cc52-4de4-b3da-3fb4c40bf2d7",
                        0.0,
                        Generate<JpegDecoding>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "Photo filters",
                    {
                        "05a2f24c-5538-485d-bf5b-c933203cb860",
                        38516344.273683,
                        "d8a33e29-5590-4d68-8478-efe1ddf13b51",
                        0.0,
                        Generate<PhotoFilters>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "Spectrogram",
                    {
                        "d6993624-9853-4b4f-afa7-011d026b5776",
                        16030170.287479,
                        "8bae3821-6401-4af7-8abb-e487e570940f",
                        0.0,
                        Generate<Spectrogram>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "Physics simulation",
                    {
                        "dc19a5f6-642d-481c-b7b6-b1b454a23cb3",
                        157.986525,
                        "f910dec0-ac4d-4ca0-894b-9b149971a9c0",
                        0.0,
                        Generate<PhysicsSimulation>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "Route finding",
                    {
                        "23e28466-5928-4100-8d00-94afddcb8282",
                        2945.422077,
                        "857c026c-bab1-496c-8b0e-2c9ffa561829",
                        0.0,
                        Generate<RouteFinding>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "FLAC decoding",
                    {
                        "f75394c8-e6b7-42f3-96bc-28e93a04a7ae",
                        114401442.339646,
                        "8cb928b5-af90-4801-9825-828d45da188d",
                        0.0,
                        Generate<FlacDecoding>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "SQLite",
                    {
                        "b21ed203-f60a-411a-a305-cbc079bb5da0",
                        14066.258003,
                        "5cd8554d-c054-4bc9-8d28-6044c504d426",
                        0.0,
                        Generate<Sqlite>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused
                    "JavaScript",
                    {
                        "b8a53be6-7912-4437-a3ab-4e1cef13d721",
                        355282.843756,
                        "15e04b6d-3d5c-453a-a8bd-b96f8dfd03b0",
                        0.0,
                        Generate<JavaScript>,
                        0,
                        false
                    }
                },
                {
                    // Single-thread only, the multi-thread entry is unused. Trial of 2026-12-17: PROVISIONAL base score
                    // (10 runs, docs/development/spread-sweep-results/trial-xz-chess-2026-12-17)
                    "Chess search",
                    {
                        "9517b60a-3ff7-4bc8-8688-3cbda427e63c",
                        82.575887,
                        "9439abf4-7e05-47a6-b9dc-d87691204be0",
                        0.0,
                        Generate<ChessSearch>,
                        0,
                        false
                    }
                },
            };
        }
    };
}

#endif //ELPIDA_BENCHMARKBASESCORES_HPP

// Per-tile render time of the fixed-frame ray tracing (1024x1024, 16x16 tiles, S x S rays per pixel), tiles in row
// order, one line per tile: "column row nanoseconds". Third argument 1: interleaved tiles (pixels column + i * 64,
// row + j * 64), as RenderInterleaved. Used to check whether the first part of a round of tiles, in a
// given order, costs the same per ray as a whole round. Build against a tree with Camera::RenderTile(..., samples):
//   clang++ -std=c++17 -O2 -static -I<tree>/include -I<tree>/src/Benchmarks/Image tile-costs.cpp -o tile-costs
#include "Elpida/Core/Float.hpp"
#include "Elpida/Graphics/Camera.hpp"
#include "Elpida/Graphics/FrameBuffer.hpp"
#include "SceneCreator.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace Elpida;
using namespace Elpida::Graphics;

int main(int argc, char** argv)
{
	std::size_t size = argc > 1 ? std::atoi(argv[1]) : 1024, samples = argc > 2 ? std::atoi(argv[2]) : 6, tile = 16;
	bool interleaved = argc > 3 && std::atoi(argv[3]) == 1;
	std::size_t tiles = size / tile;
	auto scene = Elpida::Benchmarks::Image::SceneCreator::GenerateScene<Float>();
	Camera<Float> camera({ -40.0, 40.0, 40.0 }, { 0.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 });
	FrameBuffer<Float> frame(size, size);
	camera.RenderTile(scene, frame, 0, 0, tile, tile, samples);	// warm-up
	for (std::size_t row = 0; row < size / tile; ++row)
		for (std::size_t column = 0; column < size / tile; ++column)
		{
			auto start = std::chrono::steady_clock::now();
			if (interleaved) camera.RenderInterleaved(scene, frame, column, row, tiles, tile, samples);
			else camera.RenderTile(scene, frame, column * tile, row * tile, column * tile + tile, row * tile + tile, samples);
			auto end = std::chrono::steady_clock::now();
			std::printf("%zu %zu %lld\n", column, row,
					(long long)std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
		}
	return 0;
}

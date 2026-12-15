/*
 *  Copyright (c) 2026  Ioannis Panagiotopoulos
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

// The dr_flac implementation for the FLAC decoding benchmark, from memory, without its SSE2/SSE4.1/NEON code (which it
// selects per target and, on x86, by cpuid at runtime). On x86 this also leaves out the LZCNT instruction (selected by
// cpuid), so x86 counts leading zeros in C while ARM uses its CLZ instruction
// (docs/development/third-party-libraries.md)
#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#define DR_FLAC_NO_SIMD
#include "dr_flac.h"

/* TEST ONLY (not committed): use dr_flac's LZCNT path on x86 (rep bsr = lzcnt; needs a CPU with LZCNT) */
__attribute__((constructor)) static void elpida_test_force_lzcnt(void) { drflac__gIsLZCNTSupported = DRFLAC_TRUE; }

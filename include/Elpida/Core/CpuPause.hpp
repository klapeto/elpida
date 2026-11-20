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

#ifndef ELPIDA_CORE_CPUPAUSE_HPP
#define ELPIDA_CORE_CPUPAUSE_HPP

namespace Elpida
{
	// Spin-wait hint: tells the core it is in a spin loop (frees resources for the SMT sibling, avoids the
	// memory-order mis-speculation penalty when the loop exits). The same instruction on every OS of an architecture.
	inline void CpuPause()
	{
#if defined(__x86_64__) || defined(__i386__)
		__builtin_ia32_pause();
#elif defined(__aarch64__) || defined(__arm__)
		asm volatile("yield" ::: "memory");
#elif defined(__riscv)
		asm volatile(".insn i 0x0F, 0, x0, x0, 0x010" ::: "memory");	// pause (Zihintpause); a no-op fence elsewhere
#else
		asm volatile("" ::: "memory");
#endif
	}
}

#endif //ELPIDA_CORE_CPUPAUSE_HPP

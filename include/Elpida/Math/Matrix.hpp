/*
 *  Copyright (c) 2024-2025  Ioannis Panagiotopoulos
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

//
// Created by klapeto on 12/9/2024.
//

#ifndef ELPIDA_MATH_MATRIX_HPP
#define ELPIDA_MATH_MATRIX_HPP

#include <cstddef>
#include <utility>

namespace Elpida::Math
{

	template<typename T, std::size_t R, std::size_t C>
	class Matrix
	{
		static_assert(R > 0);
		static_assert(C > 0);
	public:

		[[nodiscard]]
		constexpr std::size_t GetRows() const
		{
			return R;
		}

		[[nodiscard]]
		constexpr std::size_t GetColumns() const
		{
			return C;
		}

		T operator[](std::size_t i) const
		{
			return _values[i];
		}

		// The inverse chain is always inlined into the caller (the benchmark's timed loop). Out of line,
		// CalculateMinor uses all 16 SSE registers, and the Windows x86_64 ABI makes it save and restore
		// xmm6-xmm15 on every call: 4% slower than Linux (docs/development/parity-checks.md).
		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateInverse() const
		{
			auto det = CalculateDeterminant();
			if (det < 1e-8) return Identity();

			auto adJoint = CalculateCofactors().CalculateTranspose();
			return adJoint * (1.0 / det);
		}

		[[gnu::always_inline]]
		void CalculateInverse(Matrix<T, R, C>& out) const
		{
			auto det = CalculateDeterminant();
			if (det < 1e-8)
			{
				out = Identity();
				return;
			}

			Matrix<T, R, C> tmp;
			CalculateCofactors(tmp);
			tmp.CalculateTranspose(out);
			out *= (1.0 / det);
		}

		// The same cofactor expansion as CalculateInverse, with the same operations in the same order (bit-identical
		// results), but every determinant reads the matrix's own values: the rows and columns a minor keeps are
		// template arguments (bit masks), so no submatrix is copied. CalculateInverse copies each 3x3 and 2x2
		// submatrix to the stack with single-float stores and reads it back with wider loads, which the CPU cannot
		// forward from the store buffer (docs/development/run-to-run-spread.md).
		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateInverseDirect() const
		{
			static_assert(R == C);
			static_assert(R >= 2 && R <= 16);
			constexpr unsigned all = (1u << R) - 1;

			T det = CalculateSubDeterminant<all, all>();
			if (det < 1e-8) return Identity();

			Matrix<T, R, C> out;
			const T scale = 1.0 / det;
			SetAdjugateRows(out, scale, std::make_index_sequence<R>{});
			return out;
		}

		// Closed-form 4x4 inverse from 2x2 sub-determinants: 12 2x2 determinants of the top two (s0-s5) and bottom
		// two (c0-c5) rows, combined into the determinant and the adjugate, all in registers. Equations (29)-(31) of
		// D. Eberly, "The Laplace Expansion Theorem: Computing the Determinants and Inverses of Matrices", section 4,
		// https://www.geometrictools.com/Documentation/LaplaceExpansionTheorem.pdf
		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateInverseClosedForm() const
		{
			static_assert(R == 4 && C == 4);

			const T m00 = Get(0, 0), m01 = Get(0, 1), m02 = Get(0, 2), m03 = Get(0, 3);
			const T m10 = Get(1, 0), m11 = Get(1, 1), m12 = Get(1, 2), m13 = Get(1, 3);
			const T m20 = Get(2, 0), m21 = Get(2, 1), m22 = Get(2, 2), m23 = Get(2, 3);
			const T m30 = Get(3, 0), m31 = Get(3, 1), m32 = Get(3, 2), m33 = Get(3, 3);

			const T s0 = m00 * m11 - m10 * m01;
			const T s1 = m00 * m12 - m10 * m02;
			const T s2 = m00 * m13 - m10 * m03;
			const T s3 = m01 * m12 - m11 * m02;
			const T s4 = m01 * m13 - m11 * m03;
			const T s5 = m02 * m13 - m12 * m03;

			const T c5 = m22 * m33 - m32 * m23;
			const T c4 = m21 * m33 - m31 * m23;
			const T c3 = m21 * m32 - m31 * m22;
			const T c2 = m20 * m33 - m30 * m23;
			const T c1 = m20 * m32 - m30 * m22;
			const T c0 = m20 * m31 - m30 * m21;

			const T det = s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0;
			if (det < 1e-8) return Identity();

			const T scale = 1.0 / det;
			return Matrix<T, R, C>{
					(m11 * c5 - m12 * c4 + m13 * c3) * scale,
					(-m01 * c5 + m02 * c4 - m03 * c3) * scale,
					(m31 * s5 - m32 * s4 + m33 * s3) * scale,
					(-m21 * s5 + m22 * s4 - m23 * s3) * scale,

					(-m10 * c5 + m12 * c2 - m13 * c1) * scale,
					(m00 * c5 - m02 * c2 + m03 * c1) * scale,
					(-m30 * s5 + m32 * s2 - m33 * s1) * scale,
					(m20 * s5 - m22 * s2 + m23 * s1) * scale,

					(m10 * c4 - m11 * c2 + m13 * c0) * scale,
					(-m00 * c4 + m01 * c2 - m03 * c0) * scale,
					(m30 * s4 - m31 * s2 + m33 * s0) * scale,
					(-m20 * s4 + m21 * s2 - m23 * s0) * scale,

					(-m10 * c3 + m11 * c1 - m12 * c0) * scale,
					(m00 * c3 - m01 * c1 + m02 * c0) * scale,
					(-m30 * s3 + m31 * s1 - m32 * s0) * scale,
					(m20 * s3 - m21 * s1 + m22 * s0) * scale
			};
		}

		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateMinor() const
		{
			Matrix<T, R, C> out;
			for (std::size_t i = 0; i < R; ++i)
			{
				for (std::size_t j = 0; j < C; ++j)
				{
					out.Get(i, j) = CalculateRemovedRowColumn(i, j).CalculateDeterminant();
				}
			}

			return out;
		}

		[[gnu::always_inline]]
		void CalculateMinor(Matrix<T, R, C>& out) const
		{
			Matrix<T, R - 1, C - 1> tmp;
			for (std::size_t i = 0; i < R; ++i)
			{
				for (std::size_t j = 0; j < C; ++j)
				{
					CalculateRemovedRowColumn(i, j, tmp);
					out.Get(i, j) = tmp.CalculateDeterminant();
				}
			}
		}

		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateCofactors() const
		{
			auto minor = CalculateMinor();

			for (std::size_t i = 0, s = 1; i < R; ++i, ++s)
			{
				for (std::size_t j = s % 2; j < C; j += 2)
				{
					minor.Get(i, j) = -minor.Get(i, j);
				}
			}
			return minor;
		}

		[[gnu::always_inline]]
		void CalculateCofactors(Matrix<T, R, C>& out) const
		{
			CalculateMinor(out);

			for (std::size_t i = 0, s = 1; i < R; ++i, ++s)
			{
				for (std::size_t j = s % 2; j < C; j += 2)
				{
					out.Get(i, j) = -out.Get(i, j);
				}
			}
		}

		[[gnu::always_inline]]
		Matrix<T, R, C> CalculateTranspose() const
		{
			static_assert(R == C);
			Matrix<T, C, R> out;

			for (std::size_t i = 0; i < R; ++i)
			{
				for (std::size_t j = i; j < C; ++j)
				{
					out.Get(i, j) = Get(j, i);
					out.Get(j, i) = Get(i, j);
				}
			}

			return out;
		}

		[[gnu::always_inline]]
		void CalculateTranspose(Matrix<T, R, C>& out) const
		{
			static_assert(R == C);

			for (std::size_t i = 0; i < R; ++i)
			{
				for (std::size_t j = i; j < C; ++j)
				{
					out.Get(i, j) = Get(j, i);
					out.Get(j, i) = Get(i, j);
				}
			}
		}

		[[gnu::always_inline]]
		void CalculateRemovedRowColumn(std::size_t row, std::size_t column, Matrix<T, R - 1, C - 1>& out) const
		{
			for (std::size_t i = 0, io = 0; i < R; ++i)
			{
				if (i == row) continue;
				for (std::size_t j = 0, jo = 0; j < C; ++j)
				{
					if (j == column) continue;

					out.Get(io, jo) = Get(i, j);

					jo++;
				}
				io++;
			}
		}

		[[gnu::always_inline]]
		Matrix<T, R - 1, C - 1> CalculateRemovedRowColumn(std::size_t row, std::size_t column) const
		{
			Matrix<T, R - 1, C - 1> out;
			CalculateRemovedRowColumn(row, column, out);
			return out;
		}

		[[gnu::always_inline]]
		T CalculateDeterminant() const
		{
			static_assert(R == C);

			if constexpr (R > 2)
			{
				Matrix<T, R - 1, C - 1> tmp;
				T det = 0.0;
				T sign = 1.0;
				for (std::size_t i = 0; i < C; ++i)
				{
					CalculateRemovedRowColumn(0, i, tmp);

					det += sign * Get(0, i) * tmp.CalculateDeterminant();

					sign = -sign;
				}

				return det;
			}
			else
			{
				return (_values[0] * _values[3]) - (_values[1] * _values[2]);
			}
		}

		Matrix<T, R, C> operator-(T value) const
		{
			auto copy = *this;
			for (std::size_t i = 0; i < R * C; ++i)
			{
				copy._values[i] -= value;
			}
			return copy;
		}

		Matrix<T, R, C>& operator-=(T value) const
		{
			for (std::size_t i = 0; i < R * C; ++i)
			{
				_values[i] -= value;
			}
			return *this;
		}

		Matrix<T, R, C> operator+(T value) const
		{
			auto copy = *this;
			for (std::size_t i = 0; i < R * C; ++i)
			{
				copy._values[i] += value;
			}
			return copy;
		}

		Matrix<T, R, C>& operator+=(T value) const
		{
			for (std::size_t i = 0; i < R * C; ++i)
			{
				_values[i] += value;
			}
			return *this;
		}

		Matrix<T, R, C>& operator*=(T value) const
		{
			for (std::size_t i = 0; i < R * C; ++i)
			{
				_values[i] *= value;
			}
			return *this;
		}

		[[gnu::always_inline]]
		Matrix<T, R, C> operator*(T value) const
		{
			auto copy = *this;
			for (std::size_t i = 0; i < R * C; ++i)
			{
				copy._values[i] *= value;
			}
			return copy;
		}

		template<std::size_t Oc>
		Matrix<T, R, Oc> operator*(const Matrix<T, C, Oc>& other) const
		{
			Matrix<T, R, Oc> returnMatrix;
			for (std::size_t i = 0; i < R; ++i)
			{
				for (std::size_t j = 0; j < Oc; ++j)
				{
					T product = 0.0;
					for (std::size_t k = 0; k < C; ++k)
					{
						product += Get(i, k) * other.Get(k, j);
					}
					returnMatrix.Get(i, j) = product;
				}
			}

			return returnMatrix;
		}

		[[nodiscard]]
		T Get(std::size_t r, std::size_t c) const
		{
			return _values[r * C + c];
		}

		T& Get(std::size_t r, std::size_t c)
		{
			return _values[r * C + c];
		}

		constexpr Matrix()
				:_values{ 0.0 }
		{

		}

		static constexpr Matrix<T, R, C> Identity()
		{
			Matrix<T, R, C> ret;

			for (std::size_t i = 0; i < R * C; i += C + 1)
			{
				ret._values[i] = 1.0;
			}

			return ret;
		}

		template<class ... TValue>
		static constexpr Matrix<T, R, C> WithOnes(const TValue... values)
		{
			Matrix<T, R, C> ret{ values... };

			auto argumentCount = sizeof...(values);
			if (argumentCount >= R * C)
			{
				return ret;
			}
			for (std::size_t i = argumentCount; i < (R * C) - argumentCount; ++i)
			{
				ret._values[i] = 1.0;
			}

			return ret;
		}

		template<class ... TValue>
		constexpr explicit Matrix(const TValue... values)
				:_values{ static_cast<T>(values)... }
		{
		}

		Matrix(const Matrix<T, R, C>&) = default;
		Matrix& operator=(const Matrix<T, R, C>&) = default;
		Matrix(Matrix<T, R, C>&&) noexcept = default;
		Matrix& operator=(Matrix<T, R, C>&&) noexcept = default;
		~Matrix() = default;
	private:
		T _values[R * C];

		static constexpr unsigned LowestBit(unsigned mask)
		{
			unsigned i = 0;
			while (((mask >> i) & 1u) == 0) ++i;
			return i;
		}

		static constexpr unsigned CountBits(unsigned mask)
		{
			unsigned n = 0;
			for (; mask != 0; mask &= mask - 1) ++n;
			return n;
		}

		// Determinant of the submatrix made of the rows in Rows and the columns in Cols (bit masks), expanded along
		// its first row like CalculateDeterminant.
		template<unsigned Rows, unsigned Cols>
		[[gnu::always_inline]]
		T CalculateSubDeterminant() const
		{
			static_assert(CountBits(Rows) == CountBits(Cols) && CountBits(Rows) >= 2);

			if constexpr (CountBits(Rows) > 2)
			{
				T det = 0.0;
				T sign = 1.0;
				AddExpansionTerms<Rows, Cols>(det, sign, std::make_index_sequence<C>{});
				return det;
			}
			else
			{
				constexpr unsigned r0 = LowestBit(Rows), r1 = LowestBit(Rows & ~(1u << r0));
				constexpr unsigned c0 = LowestBit(Cols), c1 = LowestBit(Cols & ~(1u << c0));
				return (Get(r0, c0) * Get(r1, c1)) - (Get(r0, c1) * Get(r1, c0));
			}
		}

		template<unsigned Rows, unsigned Cols, std::size_t... J>
		[[gnu::always_inline]]
		void AddExpansionTerms(T& det, T& sign, std::index_sequence<J...>) const
		{
			(AddExpansionTerm<Rows, Cols, J>(det, sign), ...);
		}

		template<unsigned Rows, unsigned Cols, std::size_t J>
		[[gnu::always_inline]]
		void AddExpansionTerm(T& det, T& sign) const
		{
			if constexpr (((Cols >> J) & 1u) != 0)
			{
				constexpr unsigned row = LowestBit(Rows);
				det += sign * Get(row, J) * CalculateSubDeterminant<Rows & ~(1u << row), Cols & ~(1u << J)>();
				sign = -sign;
			}
		}

		// out(j, i) = cofactor(i, j) * scale: the transposed cofactors, as CalculateCofactors, CalculateTranspose and
		// operator* compute them.
		template<std::size_t... I>
		[[gnu::always_inline]]
		void SetAdjugateRows(Matrix<T, R, C>& out, T scale, std::index_sequence<I...>) const
		{
			(SetAdjugateRow<I>(out, scale, std::make_index_sequence<C>{}), ...);
		}

		template<std::size_t I, std::size_t... J>
		[[gnu::always_inline]]
		void SetAdjugateRow(Matrix<T, R, C>& out, T scale, std::index_sequence<J...>) const
		{
			(SetAdjugateElement<I, J>(out, scale), ...);
		}

		template<std::size_t I, std::size_t J>
		[[gnu::always_inline]]
		void SetAdjugateElement(Matrix<T, R, C>& out, T scale) const
		{
			constexpr unsigned all = (1u << R) - 1;
			T value = CalculateSubDeterminant<all & ~(1u << I), all & ~(1u << J)>();
			if constexpr (((I + J) & 1u) != 0) value = -value;
			out.Get(J, I) = value * scale;
		}

		friend class Matrix<T, C, R>;
	};

} // Elpida

#endif //ELPIDA_MATH_MATRIX_HPP

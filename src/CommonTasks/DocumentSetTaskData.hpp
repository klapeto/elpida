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

#ifndef ELPIDA_DOCUMENTSETTASKDATA_HPP
#define ELPIDA_DOCUMENTSETTASKDATA_HPP

#include "Elpida/Core/AbstractTaskData.hpp"
#include "Elpida/Core/RawTaskData.hpp"

namespace Elpida
{
	/// A set of documents stored one after the other in one buffer. The offsets (count + 1 entries, document i is
	/// [offsets[i], offsets[i + 1]) of the data) are not copied: they must outlive the data (a built-in table).
	/// GetData() and GetSize() are the whole buffer. Copies for multi-thread runs copy the buffer; a set is not split.
	class DocumentSetTaskData final : public AbstractTaskData
	{
	public:
		[[nodiscard]]
		std::size_t GetDocumentCount() const
		{
			return _count;
		}

		[[nodiscard]]
		const char* GetDocument(std::size_t index) const
		{
			return reinterpret_cast<const char*>(_data.GetData() + _offsets[index]);
		}

		[[nodiscard]]
		Size GetDocumentSize(std::size_t index) const
		{
			return _offsets[index + 1] - _offsets[index];
		}

		/// The mean size of a document: the bytes processed per document when all are processed in turn
		[[nodiscard]]
		Size GetAverageDocumentSize() const;

		[[nodiscard]]
		unsigned char* GetData() const override;
		[[nodiscard]]
		Size GetSize() const override;
		void Allocate(Size size) override;
		void ReAllocate(Size size) override;
		void Deallocate() override;
		[[nodiscard]]
		SharedPtr<Allocator> GetAllocator() const override;
		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>> Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const override;
		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>> Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const override;
		void Merge(const Vector<SharedPtr<AbstractTaskData>>& data) override;

		DocumentSetTaskData(SharedPtr<Allocator> allocator, const std::size_t* offsets, std::size_t count);
		~DocumentSetTaskData() override = default;
	private:
		RawTaskData _data;
		const std::size_t* _offsets;
		std::size_t _count;
	};
} // Elpida

#endif //ELPIDA_DOCUMENTSETTASKDATA_HPP

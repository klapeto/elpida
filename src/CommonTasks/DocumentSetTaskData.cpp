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

#include "DocumentSetTaskData.hpp"

#include "Elpida/Core/ElpidaException.hpp"

#include <cstring>

namespace Elpida
{
	DocumentSetTaskData::DocumentSetTaskData(SharedPtr<Allocator> allocator, const std::size_t* offsets,
			std::size_t count)
			: _data(std::move(allocator)), _offsets(offsets), _count(count)
	{
	}

	Size DocumentSetTaskData::GetAverageDocumentSize() const
	{
		return _count == 0 ? 0 : _offsets[_count] / _count;
	}

	unsigned char* DocumentSetTaskData::GetData() const
	{
		return _data.GetData();
	}

	Size DocumentSetTaskData::GetSize() const
	{
		return _data.GetSize();
	}

	void DocumentSetTaskData::Allocate(Size size)
	{
		_data.Allocate(size);
	}

	void DocumentSetTaskData::ReAllocate(Size size)
	{
		_data.ReAllocate(size);
	}

	void DocumentSetTaskData::Deallocate()
	{
		_data.Deallocate();
	}

	SharedPtr<Allocator> DocumentSetTaskData::GetAllocator() const
	{
		return _data.GetAllocator();
	}

	Vector<SharedPtr<AbstractTaskData>>
	DocumentSetTaskData::Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		Vector<SharedPtr<AbstractTaskData>> returnVector;
		returnVector.reserve(targetAllocators.size());

		for (auto& allocator : targetAllocators)
		{
			auto data = std::make_shared<DocumentSetTaskData>(allocator, _offsets, _count);
			if (GetSize() > 0)
			{
				data->Allocate(GetSize());
				std::memcpy(data->GetData(), GetData(), GetSize());
			}
			returnVector.push_back(std::move(data));
		}

		return returnVector;
	}

	Vector<SharedPtr<AbstractTaskData>>
	DocumentSetTaskData::Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const
	{
		throw ElpidaException("A document set cannot be split: use a copy for each thread");
	}

	void DocumentSetTaskData::Merge(const Vector<SharedPtr<AbstractTaskData>>& data)
	{
		throw ElpidaException("A document set cannot be merged: use a copy for each thread");
	}
} // Elpida

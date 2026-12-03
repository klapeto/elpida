/*
 *  Copyright (c) 2025  Ioannis Panagiotopoulos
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
// Created by klapeto on 31/10/2023.
//

#ifndef ELPIDA_SRC_ELPIDA_CORE_SIMPLETASKDATA_HPP
#define ELPIDA_SRC_ELPIDA_CORE_SIMPLETASKDATA_HPP

#include "Elpida/Core/AbstractTaskData.hpp"
#include "Elpida/Core/ElpidaException.hpp"
#include "Elpida/Core/SharedPtr.hpp"
#include <utility>
#include <vector>

namespace Elpida
{

	template<typename T>
	class SimpleTaskData : public AbstractTaskData
	{
	public:
		[[nodiscard]]
		unsigned char* GetData() const override
		{
			return reinterpret_cast<unsigned char*>(&_data);
		}

		[[nodiscard]]
		T& GetUnderlyingData()
		{
			return _data;
		}

		[[nodiscard]]
		Size GetSize() const override
		{
			return sizeof(T);
		}

		void Merge(const Vector<SharedPtr<AbstractTaskData>>& data) override
		{
			if (data.empty()) return;

			auto ptr = dynamic_cast<SimpleTaskData<T>*>(data[0].get());
			if (ptr == nullptr) throw ElpidaException("Attempted to merge a non SimpleTaskData<T>");
			if constexpr (std::is_copy_assignable_v<T>)
			{
				_data = ptr->_data;
			}
			else
			{
				_data = std::move(ptr->_data);
			}
		}

		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>>
		Copy(const Vector<SharedPtr<Allocator>>& targetAllocators) const override
		{
			Vector<SharedPtr<AbstractTaskData>> returnVector;
			returnVector.reserve(targetAllocators.size());
			for (auto& allocator : targetAllocators)
			{
				returnVector.push_back(std::make_shared<SimpleTaskData<T>>(_data, allocator));
			}

			return returnVector;
		}

		void Allocate(Size size) override
		{

		}

		void Deallocate() override
		{

		}

		void ReAllocate(Size size) override
		{

		}

		[[nodiscard]]
		SharedPtr<Allocator> GetAllocator() const override
		{
			return _allocator;
		}

		[[nodiscard]]
		Vector<SharedPtr<AbstractTaskData>>
		Split(const Vector<SharedPtr<Allocator>>& targetAllocators) const override
		{
			Vector<SharedPtr<AbstractTaskData>> returnVector;
			returnVector.reserve(targetAllocators.size());
			for (auto& allocator : targetAllocators)
			{
				returnVector.push_back(std::make_shared<SimpleTaskData<T>>(_data, allocator));
			}

			return returnVector;
		}


		template<typename ... TArgs>
		SimpleTaskData(SharedPtr<Allocator> allocator, TArgs&& ... args)
			:_data(std::forward<TArgs>(args)...), _allocator(std::move(allocator))
		{

		}

		SimpleTaskData(const T& data, SharedPtr<Allocator> allocator)
				:_data(data), _allocator(std::move(allocator))
		{

		}

		SimpleTaskData(T&& data, SharedPtr<Allocator> allocator)
				:_data(std::move(data)), _allocator(std::move(allocator))
		{

		}

		~SimpleTaskData() override = default;
	protected:
		mutable T _data;

		SharedPtr<Allocator> _allocator;
	};

} // Elpida

#endif //ELPIDA_SRC_ELPIDA_CORE_SIMPLETASKDATA_HPP

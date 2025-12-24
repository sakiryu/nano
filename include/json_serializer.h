#pragma once

#include <istream>

#include <json.hpp>

#include "serialization.h"

class JsonSerializer {
	template <class Type>
	static Type deserialize_impl(const nlohmann::json& j)
	{
		Type obj{};

		serialization::for_each(Type::properties(), [&](auto prop)
		{
			using PropType = typename decltype(prop)::Type;

			if constexpr (serialization::Reflectable<PropType>)
			{
				obj.*(prop.ptr) = deserialize_impl<PropType>(j.at(prop.name));
			}
			else
			{
				obj.*(prop.ptr) = j.at(prop.name).get<PropType>();
			}
		});

		return obj;
	}

public:
	template <class Type>
	static Type deserialize(std::istream& in)
	{
		nlohmann::json j;
		in >> j;
		return deserialize_impl<Type>(j);
	}
};

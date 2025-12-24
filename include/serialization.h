#pragma once

#include <functional>
#include <tuple>
#include <type_traits>
#include <utility>

#define SERIALIZABLE(...)                         \
  friend class JsonSerializer;                    \
  static constexpr auto properties() {            \
    return serialization::pack_props(__VA_ARGS__);\
  }

namespace serialization {
	template <class Class, class Member>
	struct Property {
		const char* name;
		Member Class::* ptr;
		using Type = Member;
	};

	template <class Class, class Member>
	constexpr auto make_property(const char* name, Member Class::* ptr) {
		return Property<Class, Member>{ name, ptr };
	}

	template <class T>
	concept Reflectable = requires { T::properties(); };

	template <class Tuple, class F>
	constexpr void for_each(Tuple&& t, F&& f) {
		std::apply([&](auto&&... elems) { (std::invoke(f, elems), ...); },
			std::forward<Tuple>(t));
	}

	template <class>
	struct member_ptr_class;

	template <class C, class M>
	struct member_ptr_class<M C::*> { using type = C; };

	template <class... Args>
		requires ((sizeof...(Args) % 2) == 0)
	constexpr auto pack_props(Args&&... args)
	{
		auto a = std::forward_as_tuple(std::forward<Args>(args)...);

		using FirstPtr = std::remove_reference_t<decltype(std::get<1>(a))>;
		using Class = typename member_ptr_class<FirstPtr>::type;

		constexpr std::size_t N = sizeof...(Args) / 2;

		return [&]<std::size_t... I>(std::index_sequence<I...>)
		{
			return std::make_tuple(
				make_property<Class>(std::get<2 * I>(a), std::get<2 * I + 1>(a))...
			);
		}(std::make_index_sequence<N>{});
	}
}

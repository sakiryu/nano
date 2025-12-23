#pragma once

#include <concepts>
#include <functional>
#include <istream>
#include <tuple>
#include <type_traits>
#include <utility>

#include <json.hpp>

#define JSON_PROPERTIES(...)                      \
  friend class JsonSerializer;                    \
  static constexpr auto properties() {            \
    return cxx::pack_props(__VA_ARGS__);          \
  }

namespace cxx {
  using json = nlohmann::json;

  template <class Class, class Member>
  struct DataProperty {
    const char* name;
    Member Class::* ptr;
    using Type = Member;
  };

  template <class Class, class Member>
  constexpr auto make_property(const char* name, Member Class::* ptr) {
    return DataProperty<Class, Member>{ name, ptr };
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

class JsonSerializer {
  template <class Type>
  static Type deserialize_json(const cxx::json& j)
  {
    Type obj{};

    cxx::for_each(Type::properties(), [&](auto prop)
	{
      using PropType = typename decltype(prop)::Type;

      if constexpr (cxx::Reflectable<PropType>)
	  {
        obj.*(prop.ptr) = deserialize_json<PropType>(j.at(prop.name));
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
    cxx::json j;
    in >> j;
    return deserialize_json<Type>(j);
  }
};

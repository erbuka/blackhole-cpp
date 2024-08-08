#pragma once

#include <tuple>

namespace bl {

  template <typename T>
  struct reflection_class;

  template <typename T>
  struct reflect;

  template <typename T>
  struct reflect {

    using refl = reflection_class<T>;
    using field_list_type = decltype(refl::field_list);
    static constexpr std::size_t field_count = std::tuple_size<field_list_type>();

    template <typename V>
    static constexpr bool is_valid_field = false;

    template <typename FieldType>
    static constexpr bool is_valid_field<FieldType T::* const> = true;

    template<std::size_t I>
    static constexpr auto& get_field_ptr() {
      // TODO: try put this on the require clause
      static_assert(is_valid_field<typename std::tuple_element<I, field_list_type>::type>, "Not a valid field!");
      return std::get<I>(refl::field_list);
    }

    template<std::size_t I>
    static constexpr const auto& get_field(const T& instance) {
      auto ptr = get_field_ptr<I>();
      return instance.*ptr;
    }

    template<typename Callable>
    static constexpr void for_each_field(const T& instance, Callable&& callable) {
      ([&]<std::size_t... Is>(std::index_sequence<Is...>) {
        (callable(get_field_ptr<Is>(), get_field<Is>(instance)), ...);
      })(std::make_index_sequence<field_count>());
    }

    template<typename Callable>
    static constexpr void for_each_field_ptr(Callable&& callable) {
      ([&]<std::size_t... Is>(std::index_sequence<Is...>) {
        (callable(get_field_ptr<Is>()), ...);
      })(std::make_index_sequence<field_count>());
    }

  };

} 

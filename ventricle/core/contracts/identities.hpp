#pragma once

/**
 * @file
 * @brief Generic typed identity storage shared by simulator components and extensions.
 *
 * Extensions define key types satisfying @ref vcle::IdentityKey and use @ref vcle::IdentityProvider
 * to store their values. Identities may be added via setting respective value for the first time
 * and then update it if identity should change. Node may have any number of identities associated with it,
 * used either for technical applications (in integration code, to associate nodes with objects in external simulators)
 * or network protocols to identify network user. For application-level code, prefer application state.
 */

#include <any>
#include <concepts>
#include <type_traits>
#include <typeindex>
#include <unordered_map>
#include <utility>

namespace vcle {

	/// @brief Identity key exposing an unqualified, copy-constructible value type through @c Value.
	template <typename Key>
	concept IdentityKey = requires {
		typename Key::Value;
		requires std::same_as<typename Key::Value, std::decay_t<typename Key::Value>>;
		requires std::copy_constructible<typename Key::Value>;
	};

	/**
	 * @brief Owns one identity value per key type satisfying @ref IdentityKey.
	 *
	 * Use @ref set to insert or replace an identity, @ref find to borrow it, and @ref erase to remove
	 * it. Access is read-only so all updates pass through the provider.
	 */
	class IdentityProvider {
	public:
		/// Insert or replace the value for @p Key without affecting other identity kinds.
		template <IdentityKey Key>
		void set(typename Key::Value value) {
			holder_.insert_or_assign(std::type_index{typeid(Key)}, std::make_any<typename Key::Value>(std::move(value)));
		}

		/**
		 * @brief Borrow the value for @p Key, or return nullptr when it is absent.
		 *
		 * Replacing or erasing this identity invalidates the returned pointer, as does destroying or
		 * assigning to the provider. Updating other identity kinds preserves the pointer.
		 */
		template <IdentityKey Key>
		const typename Key::Value* find() const {
			if (const auto it = holder_.find(std::type_index{typeid(Key)}); it != holder_.end()) {
				return std::any_cast<typename Key::Value>(&it->second);
			}

			return nullptr;
		}

		/// Remove the value for @p Key and report whether it existed.
		template <IdentityKey Key>
		bool erase() {
			return holder_.erase(std::type_index{typeid(Key)}) != 0;
		}

	private:
		std::unordered_map<std::type_index, std::any> holder_;
	};

} // namespace vcle

// bank.hpp — Lab 1.1 (C++17): accounts that many threads move money between.
// Each account has its own std::mutex. You write transfer() and total() in bank.cpp.
#ifndef BANK_HPP
#define BANK_HPP

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <vector>

enum class Transfer { Ok, Invalid, InsufficientFunds };

class Bank {
public:
	Bank(std::size_t n, std::int64_t initial); // given
	std::size_t size() const { return acc_.size(); }
	std::int64_t balance(std::size_t i) const; // given: one balance, under its lock

	// Move `amount` from `from` to `to`, all or nothing.
	// Invalid: from == to, an index out of range, or amount <= 0.
	Transfer transfer(std::size_t from, std::size_t to, std::int64_t amount);

	// The sum of all balances as one consistent snapshot.
	std::int64_t total() const;

private:
	struct Account {
		mutable std::mutex m; // protects balance
		std::int64_t balance = 0;
	};
	std::vector<Account> acc_; // built once with n elements: a mutex never moves
};

#endif

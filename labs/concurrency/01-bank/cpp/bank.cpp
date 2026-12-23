// bank.cpp — Lab 1.1. transfer() and total() work in one thread but take no locks, so
// concurrent transfers race. Fix both (see the TODOs).
#include "bank.hpp"

Bank::Bank(std::size_t n, std::int64_t initial) : acc_(n)
{
	for (auto &a : acc_)
		a.balance = initial;
}

std::int64_t Bank::balance(std::size_t i) const
{
	std::lock_guard<std::mutex> g(acc_.at(i).m);
	return acc_[i].balance;
}

Transfer Bank::transfer(std::size_t from, std::size_t to, std::int64_t amount)
{
	if (from == to || from >= acc_.size() || to >= acc_.size() || amount <= 0)
		return Transfer::Invalid;

	// TODO: hold BOTH locks from the funds check to the last write. Take them in one
	// global order (lower index first), or let std::scoped_lock(a.m, b.m) pick an order
	// that cannot deadlock. "Lock from, then to" deadlocks when two transfers go in
	// opposite directions. RAII guards unlock on every return path.
	Account &src = acc_[from], &dst = acc_[to];
	if (src.balance < amount)
		return Transfer::InsufficientFunds;
	src.balance -= amount;
	dst.balance += amount;
	return Transfer::Ok;
}

std::int64_t Bank::total() const
{
	// TODO: lock EVERY account in index order (e.g. a std::vector<std::unique_lock<std::mutex>>),
	// then add the balances. Locking one at a time lets a transfer move money from an
	// account you have not counted to one you already counted.
	std::int64_t sum = 0;
	for (const auto &a : acc_)
		sum += a.balance;
	return sum;
}

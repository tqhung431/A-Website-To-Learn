// bank.cpp — Lab 1.1, reference solution: locks are always taken in index order, so no
// cycle of threads waiting for each other can form.
#include "bank.hpp"

#include <algorithm>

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

	Account &lo = acc_[std::min(from, to)], &hi = acc_[std::max(from, to)];
	std::lock_guard<std::mutex> g1(lo.m); // lower index first, always
	std::lock_guard<std::mutex> g2(hi.m);
	Account &src = acc_[from], &dst = acc_[to];
	if (src.balance < amount)
		return Transfer::InsufficientFunds;
	src.balance -= amount;
	dst.balance += amount;
	return Transfer::Ok;
}

std::int64_t Bank::total() const
{
	std::vector<std::unique_lock<std::mutex>> held;
	held.reserve(acc_.size());
	for (const auto &a : acc_)
		held.emplace_back(a.m); // index order, like transfer()
	std::int64_t sum = 0;
	for (const auto &a : acc_)
		sum += a.balance;
	return sum; // the guards unlock when `held` goes out of scope
}

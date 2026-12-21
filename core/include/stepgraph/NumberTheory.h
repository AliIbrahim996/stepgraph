//! @copyright 2022-2026 Ali Ibrahim. Licensed under the MIT License (see LICENSE).
//! @author Ali Ibrahim
//!
//! Small modular-arithmetic helpers shared by RSA, Diffie-Hellman and digital signatures. They
//! work on numbers below 2^31, so every product fits in 64 bits. Teaching code: real
//! cryptography needs numbers thousands of bits long and constant-time arithmetic.

#ifndef STEPGRAPH_NUMBER_THEORY_H
#define STEPGRAPH_NUMBER_THEORY_H

#include <cstdint>

namespace stepgraph
{
	//! base^exponent mod modulus by square-and-multiply.
	//! @param[in] base     Any value; it is reduced mod modulus first.
	//! @param[in] exponent 0 or more; base^0 is 1.
	//! @param[in] modulus  1 to 2^32; mod 1 every value is 0.
	//! @returns the result, from 0 to modulus - 1.
	inline std::uint64_t modPow(std::uint64_t base, std::uint64_t exponent, std::uint64_t modulus)
	{
		if (modulus == 1) return 0;
		std::uint64_t result = 1;
		base %= modulus;
		while (exponent > 0)
		{
			if (exponent & 1) result = result * base % modulus;
			base = base * base % modulus;
			exponent >>= 1;
		}
		return result;
	}

	//! The result of the extended Euclidean algorithm: a * x + b * y = gcd.
	struct ExtendedGcd
	{
		std::int64_t gcd{ 0 };
		std::int64_t x{ 0 };
		std::int64_t y{ 0 };
	};

	//! Extended Euclidean algorithm on two values that are not both 0.
	//! @returns gcd(a, b) and x, y with a * x + b * y = gcd(a, b).
	inline ExtendedGcd extendedGcd(std::int64_t a, std::int64_t b)
	{
		std::int64_t oldR = a, r = b, oldS = 1, s = 0, oldT = 0, t = 1;
		while (r != 0)
		{
			const std::int64_t q = oldR / r;
			std::int64_t next = oldR - q * r; oldR = r; r = next;
			next = oldS - q * s; oldS = s; s = next;
			next = oldT - q * t; oldT = t; t = next;
		}
		return { oldR, oldS, oldT };
	}

	//! The inverse of a mod m: the d in 0 .. m - 1 with a * d mod m = 1.
	//! @returns the inverse, or -1 when gcd(a, m) is not 1 (or m < 2).
	inline std::int64_t modInverse(std::int64_t a, std::int64_t m)
	{
		if (m < 2) return -1;
		const ExtendedGcd e = extendedGcd(((a % m) + m) % m, m);
		if (e.gcd != 1) return -1;
		return ((e.x % m) + m) % m;
	}

	//! @returns whether n is prime, by trial division (fine below 2^31).
	inline bool isPrime(std::uint64_t n)
	{
		if (n < 2) return false;
		if (n % 2 == 0) return n == 2;
		for (std::uint64_t d = 3; d * d <= n; d += 2)
		{
			if (n % d == 0) return false;
		}
		return true;
	}
}
#endif // !STEPGRAPH_NUMBER_THEORY_H

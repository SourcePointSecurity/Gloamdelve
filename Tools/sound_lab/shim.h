// The little of the engine that the sound makers need, so that Tools/sound_lab.py can compile them alone. Not part of the game.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using int8 = std::int8_t; using int16 = std::int16_t; using int32 = std::int32_t; using int64 = std::int64_t;
using uint8 = std::uint8_t; using uint16 = std::uint16_t; using uint32 = std::uint32_t; using uint64 = std::uint64_t;
using TCHAR = char;
#define TEXT(X) X
#define UENUM(...)
#define UMETA(...)
#define UE_PI 3.1415926535897932f
#define UE_TWO_PI 6.283185307179586f
#define UE_ARRAY_COUNT(A) (sizeof(A) / sizeof((A)[0]))
constexpr int32 INDEX_NONE = -1;

struct FMath
{
	template <class T> static T Abs(T A) { return A < T(0) ? -A : A; }
	template <class A, class B> static auto Max(A X, B Y) { using T = decltype(X + Y); return T(X) >= T(Y) ? T(X) : T(Y); }
	template <class A, class B> static auto Min(A X, B Y) { using T = decltype(X + Y); return T(X) <= T(Y) ? T(X) : T(Y); }
	template <class A, class B, class C> static auto Clamp(A X, B Low, C High) { return Max(Min(X, High), Low); }
	static float Sin(float A) { return std::sin(A); }
	static float Cos(float A) { return std::cos(A); }
	static float Tan(float A) { return std::tan(A); }
	static float Exp(float A) { return std::exp(A); }
	static float Loge(float A) { return std::log(A); }
	static float Pow(float A, float B) { return std::pow(A, B); }
	static float Sqrt(float A) { return std::sqrt(A); }
	static float Fmod(float A, float B) { return std::fmod(A, B); }
	template <class A, class B> static float Lerp(A X, A Y, B T) { return X + (Y - X) * T; }
	static int32 CeilToInt32(float A) { return static_cast<int32>(std::ceil(A)); }
	static int32 FloorToInt32(float A) { return static_cast<int32>(std::floor(A)); }
	static int32 RoundToInt32(float A) { return static_cast<int32>(std::floor(A + 0.5f)); }
};

template <class T> struct TArray
{
	std::vector<T> V;
	int32 Num() const { return static_cast<int32>(V.size()); }
	void SetNum(int32 N) { V.resize(N); }
	void SetNumZeroed(int32 N) { V.assign(N, T()); }
	void SetNumUninitialized(int32 N) { V.resize(N); }
	void Init(const T& A, int32 N) { V.assign(N, A); }
	void Reserve(int32 N) { V.reserve(N); }
	int32 Add(const T& A) { V.push_back(A); return Num() - 1; }
	T& operator[](int32 I) { return V[I]; }
	const T& operator[](int32 I) const { return V[I]; }
	T& Last() { return V.back(); }
	const T& Last() const { return V.back(); }
	auto begin() { return V.begin(); }
	auto end() { return V.end(); }
	auto begin() const { return V.begin(); }
	auto end() const { return V.end(); }
};

template <class T> struct TConstArrayView
{
	const T* P; int32 N;
	template <size_t Count> TConstArrayView(const T(&A)[Count]) : P(A), N(static_cast<int32>(Count)) {}
	int32 Num() const { return N; }
	const T& operator[](int32 I) const { return P[I]; }
};

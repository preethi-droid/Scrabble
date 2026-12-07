#pragma once
#include <array>
#include <cstddef>
#include <stdexcept>


template <typename T, int Rows, int Cols>
class Grid {
public:
    [[nodiscard]] bool inBounds(int r, int c) const { return r >= 0 && r < Rows && c >= 0 && c < Cols; }

    // grid(r, c) is bounds-checked.
    T& operator()(int r, int c) { check(r, c); return data_[index(r, c)]; }
    const T& operator()(int r, int c) const { check(r, c); return data_[index(r, c)]; }

    // Iterators, so range-for works: for (auto& cell : grid) { ... }
    auto begin() { return data_.begin(); }
    auto end() { return data_.end(); }
    auto begin() const { return data_.begin(); }
    auto end() const { return data_.end(); }

private:
    static std::size_t index(int r, int c) { return static_cast<std::size_t>(r * Cols + c); }
    void check(int r, int c) const {
        if (!inBounds(r, c)) throw std::out_of_range("Grid index out of range");
    }
    std::array<T, static_cast<std::size_t>(Rows * Cols)> data_{};
};

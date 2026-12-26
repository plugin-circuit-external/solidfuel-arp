#pragma once

#include <algorithm>
#include <array>

// The part of juce::SortedSet that the audio thread needs, without its allocations: juce::SortedSet gives back storage whenever
// something is removed, whatever was reserved. What doesn't fit is ignored.
template <typename Type, int capacity>
class FixedSortedSet {
public:
    int size() const { return count_; }
    bool isEmpty() const { return count_ == 0; }
    const Type *begin() const { return items_.data(); }
    const Type *end() const { return items_.data() + count_; }
    Type operator[](int index) const { return index >= 0 && index < count_ ? items_[static_cast<size_t>(index)] : Type{}; }

    void clearQuick() { count_ = 0; }

    // Replaces an equal item
    void add(const Type &item) {
        auto *position = std::lower_bound(items_.data(), items_.data() + count_, item);
        if (position != end() && *position == item) {
            *position = item;
        } else if (count_ < capacity) {
            std::move_backward(position, items_.data() + count_, items_.data() + count_ + 1);
            *position = item;
            ++count_;
        }
    }

    void removeValue(const Type &item) {
        auto *position = std::lower_bound(items_.data(), items_.data() + count_, item);
        if (position != end() && *position == item) {
            std::move(position + 1, items_.data() + count_, position);
            --count_;
        }
    }

    int indexOf(const Type &item) const {
        const auto *position = std::lower_bound(begin(), end(), item);
        return position != end() && *position == item ? static_cast<int>(position - begin()) : -1;
    }

    bool contains(const Type &item) const { return indexOf(item) >= 0; }

private:
    std::array<Type, static_cast<size_t>(capacity)> items_{};
    int count_ = 0;
};

// The keys that are held
using NoteSet = FixedSortedSet<int, 128>;

// Never negative, for slots before the start of the song
inline int wrapped(int value, int length) {
    const int rest = value % length;
    return rest < 0 ? rest + length : rest;
}

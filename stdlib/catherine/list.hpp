#pragma once

#include <algorithm>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

namespace catherine {

template <typename T>
class List {
public:
    List() = default;
    List(std::initializer_list<T> init) : data_(init) {}

    static std::string cath_type_name() {
        return "list";
    }

    T& at_ref(int index) {
        if (index < 0 || index >= static_cast<int>(data_.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(index));
        }
        return data_[static_cast<size_t>(index)];
    }

    const T& at_ref(int index) const {
        if (index < 0 || index >= static_cast<int>(data_.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(index));
        }
        return data_[static_cast<size_t>(index)];
    }

    int len() const {
        return static_cast<int>(data_.size());
    }

    bool isEmpty() const {
        return data_.empty();
    }

    void push(const T& item) {
        data_.push_back(item);
    }

    T pop() {
        if (data_.empty()) {
            throw std::runtime_error("pop() called on empty list");
        }
        T val = data_.back();
        data_.pop_back();
        return val;
    }

    T get(int index) const {
        if (index < 0 || index >= static_cast<int>(data_.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(index));
        }
        return data_[static_cast<size_t>(index)];
    }

    void set(int index, const T& item) {
        if (index < 0 || index >= static_cast<int>(data_.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(index));
        }
        data_[static_cast<size_t>(index)] = item;
    }

    bool contains(const T& item) const {
        return std::find(data_.begin(), data_.end(), item) != data_.end();
    }

    int indexOf(const T& item) const {
        auto it = std::find(data_.begin(), data_.end(), item);
        if (it == data_.end()) {
            return -1;
        }
        return static_cast<int>(it - data_.begin());
    }

    void insert(int index, const T& item) {
        if (index < 0 || index > static_cast<int>(data_.size())) {
            throw std::runtime_error("list insert index out of bounds: " + std::to_string(index));
        }
        data_.insert(data_.begin() + index, item);
    }

    bool remove(const T& item) {
        auto it = std::find(data_.begin(), data_.end(), item);
        if (it == data_.end()) {
            return false;
        }
        data_.erase(it);
        return true;
    }

    void removeAt(int index) {
        if (index < 0 || index >= static_cast<int>(data_.size())) {
            throw std::runtime_error("list index out of bounds: " + std::to_string(index));
        }
        data_.erase(data_.begin() + index);
    }

    T first() const {
        if (data_.empty()) {
            throw std::runtime_error("first() called on empty list");
        }
        return data_.front();
    }

    T last() const {
        if (data_.empty()) {
            throw std::runtime_error("last() called on empty list");
        }
        return data_.back();
    }

    void reverse() {
        std::reverse(data_.begin(), data_.end());
    }

    void sort() {
        std::sort(data_.begin(), data_.end());
    }

    List<T> slice(int start, int count) const {
        List<T> out;
        if (count <= 0 || start >= static_cast<int>(data_.size())) {
            return out;
        }
        if (start < 0) {
            count += start;
            start = 0;
            if (count <= 0) {
                return out;
            }
        }
        int end = std::min(static_cast<int>(data_.size()), start + count);
        for (int i = start; i < end; ++i) {
            out.push(data_[static_cast<size_t>(i)]);
        }
        return out;
    }

    void clear() {
        data_.clear();
    }

    const std::vector<T>& raw() const {
        return data_;
    }

private:
    std::vector<T> data_;
};

template <typename T>
inline std::string to_str(const List<T>& list) {
    const auto& raw = list.raw();
    std::string out = "[";
    for (size_t i = 0; i < raw.size(); ++i) {
        if (i > 0) {
            out += ", ";
        }
        out += to_str(raw[i]);
    }
    out += "]";
    return out;
}

} // namespace catherine

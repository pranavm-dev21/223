#pragma once

#include <cstddef>
#include <memory>

#include "model_verifier.h"

namespace flowdictate::utils {

template <typename T>
class SecureBuffer {
public:
    explicit SecureBuffer(std::size_t count)
        : data_(std::make_unique<T[]>(count)), size_(count)
    {
    }

    ~SecureBuffer()
    {
        if (data_) {
            ModelVerifier::secureZero(data_.get(), size_ * sizeof(T));
        }
    }

    T* data() noexcept { return data_.get(); }
    const T* data() const noexcept { return data_.get(); }
    std::size_t size() const noexcept { return size_; }

    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;
    SecureBuffer(SecureBuffer&&) = default;
    SecureBuffer& operator=(SecureBuffer&&) = default;

private:
    std::unique_ptr<T[]> data_;
    std::size_t size_ = 0;
};

} // namespace flowdictate::utils

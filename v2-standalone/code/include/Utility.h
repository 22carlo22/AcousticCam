#pragma once

#include <array>

namespace Utility{
    template<typename T, size_t N>
    using _1D = std::array<T, N>;

    template<typename T, size_t Rows, size_t Cols>
    using _2D = std::array<std::array<T, Cols>, Rows>;

    template<typename T, size_t Rows, size_t Cols, size_t Depth>
    using _3D = std::array<std::array<std::array<T, Depth>, Cols>, Rows>;

    template<typename T, size_t Rows, size_t Cols, size_t Depth, size_t W>
    using _4D = std::array<std::array<std::array<std::array<T, W>, Depth>, Cols>, Rows>;

    template<typename T>
    class PointerWrapper4D {
        public:
            T* ptr;
            _1D<size_t, 4> shape;

            PointerWrapper4D(): ptr(nullptr) {}
            
            void init(T* ptr, _1D<size_t, 4> shape) {
                this->ptr = ptr;
                this->shape = shape;
            }

            inline T& at(size_t i, size_t j, size_t k, size_t l) {
                return ptr[i * (shape[1] * shape[2] * shape[3]) + j * (shape[2] * shape[3]) + k * shape[3] + l];
            }
    };

    template<typename T>
    class PointerWrapper3D {
        public:
            T* ptr;
            _1D<size_t, 3> shape;

            PointerWrapper3D(): ptr(nullptr) {}
            
            void init(T* ptr, _1D<size_t, 3> shape) {
                this->ptr = ptr;
                this->shape = shape;
            }

            inline T& at(size_t i, size_t j, size_t k) {
                return ptr[i * (shape[1] * shape[2]) + j * shape[2] + k];
            }
    };

    template<typename T>
    class PointerWrapper2D {
        public:
            T* ptr;
            _1D<size_t, 2> shape;

            PointerWrapper2D() : ptr(nullptr) {}
            
            void init(T* ptr, _1D<size_t, 2> shape) {
                this->ptr = ptr;
                this->shape = shape;
            }

            inline T& at(size_t i, size_t j) {
                return ptr[i * shape[1] + j];
            }

    };

    template <typename T>
    class PointerWrapper1D {
        public:
            T* ptr;
            std::size_t shape;

            PointerWrapper1D() : ptr(nullptr) {}

            void init(T* ptr, std::size_t shape) {
                this->ptr = ptr;
                this->shape = shape;
            }

            inline T& at(std::size_t i) {
                return ptr[i];
            }
    };
}
// =============================================================================
//  Heap.h  -  Binary Heap family for the Intelligent Financial Trading and
//             Decision Support System
//
//  Owner : Member 1
//  Classes:
//      BinaryHeap<T, Compare>  generic array-backed binary heap
//      MinHeap<T>              smallest element at the root
//      MaxHeap<T>              largest element at the root
//      TopK<T>                 keeps the K largest items seen (Market Movers)
//
//  Where it is used in the project
//      MinHeap -> event scheduler (order arrivals, news shocks, candle closes
//                 ordered by time, earliest event first)
//      MaxHeap -> most-traded symbols, and top gainers / losers ranking
//      TopK    -> "Top-k movers" over 20-50 simulated symbols
//
//  Complexity (n = number of elements)
//      push           O(log n)   (amortised, array doubles when full)
//      pop            O(log n)
//      top / peek     O(1)
//      replaceTop     O(log n)
//      buildFrom      O(n)       (Floyd's bottom-up heap construction)
//      TopK::offer    O(log k)
//
//  Implementation notes
//      * No std::vector / std::priority_queue: the storage is a raw dynamic
//        array managed by the class itself (rule of five implemented).
//      * Compare(a, b) must return true when `a` belongs CLOSER TO THE ROOT
//        than `b`.  MinHeap uses operator<, MaxHeap uses operator>.
//      * The heap counts comparisons and swaps.  The "DS X-Ray" overlay in the
//        GUI reads these, and at(i) lets it draw the array and the tree.
//
//  Array layout (0-based):   parent(i) = (i-1)/2
//                            left(i)   = 2i+1
//                            right(i)  = 2i+2
// =============================================================================
#ifndef HEAP_H
#define HEAP_H

#include <cstddef>
#include <stdexcept>
#include <utility>

// ----------------------------- comparators ----------------------------------
template <typename T>
struct LessCmp {
    bool operator()(const T& a, const T& b) const { return a < b; }
};

template <typename T>
struct GreaterCmp {
    bool operator()(const T& a, const T& b) const { return b < a; }
};

// ------------------------------ BinaryHeap ----------------------------------
template <typename T, typename Compare>
class BinaryHeap {
public:
    explicit BinaryHeap(std::size_t initialCapacity = 16, Compare cmp = Compare())
        : data_(nullptr), size_(0), cap_(0), cmp_(cmp), comparisons_(0), swaps_(0) {
        reserve(initialCapacity == 0 ? 1 : initialCapacity);
    }

    BinaryHeap(const BinaryHeap& other)
        : data_(nullptr), size_(0), cap_(0), cmp_(other.cmp_),
          comparisons_(other.comparisons_), swaps_(other.swaps_) {
        reserve(other.cap_);
        for (std::size_t i = 0; i < other.size_; ++i) data_[i] = other.data_[i];
        size_ = other.size_;
    }

    BinaryHeap& operator=(const BinaryHeap& other) {
        if (this != &other) {
            BinaryHeap copy(other);
            swapWith(copy);
        }
        return *this;
    }

    BinaryHeap(BinaryHeap&& other) noexcept
        : data_(other.data_), size_(other.size_), cap_(other.cap_), cmp_(other.cmp_),
          comparisons_(other.comparisons_), swaps_(other.swaps_) {
        other.data_ = nullptr;
        other.size_ = other.cap_ = 0;
    }

    BinaryHeap& operator=(BinaryHeap&& other) noexcept {
        if (this != &other) {
            delete[] data_;
            data_ = other.data_;
            size_ = other.size_;
            cap_ = other.cap_;
            cmp_ = other.cmp_;
            comparisons_ = other.comparisons_;
            swaps_ = other.swaps_;
            other.data_ = nullptr;
            other.size_ = other.cap_ = 0;
        }
        return *this;
    }

    ~BinaryHeap() { delete[] data_; }

    // ------------------------------ queries ---------------------------------
    bool        empty()    const { return size_ == 0; }
    std::size_t size()     const { return size_; }
    std::size_t capacity() const { return cap_; }

    // Highest-priority element (the root). Throws if the heap is empty.
    const T& top() const {
        if (size_ == 0) throw std::out_of_range("BinaryHeap::top on empty heap");
        return data_[0];
    }

    // Read-only access to the raw array slot i (used by the DS X-Ray overlay
    // to draw the heap as an array and as a tree).
    const T& at(std::size_t i) const {
        if (i >= size_) throw std::out_of_range("BinaryHeap::at index out of range");
        return data_[i];
    }

    static std::size_t parentIndex(std::size_t i) { return (i - 1) / 2; }
    static std::size_t leftIndex(std::size_t i)   { return 2 * i + 1; }
    static std::size_t rightIndex(std::size_t i)  { return 2 * i + 2; }

    // ----------------------------- operations -------------------------------
    // O(log n) amortised
    void push(const T& value) {
        if (size_ == cap_) reserve(cap_ * 2);
        data_[size_] = value;
        siftUp(size_);
        ++size_;
    }

    // Removes and returns the root. O(log n). Throws if empty.
    T pop() {
        if (size_ == 0) throw std::out_of_range("BinaryHeap::pop on empty heap");
        T result = data_[0];
        --size_;
        if (size_ > 0) {
            data_[0] = data_[size_];
            siftDown(0);
        }
        return result;
    }

    // Replaces the root with `value` and restores the heap; returns the old
    // root. Cheaper than pop() + push(). O(log n).
    T replaceTop(const T& value) {
        if (size_ == 0) throw std::out_of_range("BinaryHeap::replaceTop on empty heap");
        T old = data_[0];
        data_[0] = value;
        siftDown(0);
        return old;
    }

    // Floyd's bottom-up construction from an array. O(n). Replaces contents.
    void buildFrom(const T* items, std::size_t n) {
        clear();
        if (n > cap_) reserve(n);
        for (std::size_t i = 0; i < n; ++i) data_[i] = items[i];
        size_ = n;
        if (size_ > 1) {
            for (std::size_t i = size_ / 2; i-- > 0;) siftDown(i);
        }
    }

    void clear() { size_ = 0; }

    // Verifies the heap property for every node. Useful in tests.
    bool isValidHeap() const {
        for (std::size_t i = 1; i < size_; ++i) {
            if (cmp_(data_[i], data_[parentIndex(i)])) return false;
        }
        return true;
    }

    // ---------------------------- statistics --------------------------------
    unsigned long long comparisons() const { return comparisons_; }
    unsigned long long swaps()       const { return swaps_; }
    void resetStats() { comparisons_ = 0; swaps_ = 0; }

private:
    T*                 data_;
    std::size_t        size_;
    std::size_t        cap_;
    Compare            cmp_;
    unsigned long long comparisons_;
    unsigned long long swaps_;

    void reserve(std::size_t newCap) {
        if (newCap <= cap_) return;
        T* fresh = new T[newCap];
        for (std::size_t i = 0; i < size_; ++i) fresh[i] = data_[i];
        delete[] data_;
        data_ = fresh;
        cap_ = newCap;
    }

    void swapWith(BinaryHeap& o) {
        std::swap(data_, o.data_);
        std::swap(size_, o.size_);
        std::swap(cap_, o.cap_);
        std::swap(cmp_, o.cmp_);
        std::swap(comparisons_, o.comparisons_);
        std::swap(swaps_, o.swaps_);
    }

    void swapSlots(std::size_t a, std::size_t b) {
        T tmp = data_[a];
        data_[a] = data_[b];
        data_[b] = tmp;
        ++swaps_;
    }

    // Moves the element at i up while it outranks its parent.
    void siftUp(std::size_t i) {
        while (i > 0) {
            std::size_t p = parentIndex(i);
            ++comparisons_;
            if (cmp_(data_[i], data_[p])) {
                swapSlots(i, p);
                i = p;
            } else {
                break;
            }
        }
    }

    // Moves the element at i down while a child outranks it.
    void siftDown(std::size_t i) {
        for (;;) {
            std::size_t l = leftIndex(i);
            std::size_t r = rightIndex(i);
            std::size_t best = i;
            if (l < size_) {
                ++comparisons_;
                if (cmp_(data_[l], data_[best])) best = l;
            }
            if (r < size_) {
                ++comparisons_;
                if (cmp_(data_[r], data_[best])) best = r;
            }
            if (best == i) break;
            swapSlots(i, best);
            i = best;
        }
    }
};

// ------------------------------- MinHeap ------------------------------------
// Smallest element at the root (earliest event first in the scheduler).
template <typename T>
class MinHeap : public BinaryHeap<T, LessCmp<T> > {
public:
    explicit MinHeap(std::size_t initialCapacity = 16)
        : BinaryHeap<T, LessCmp<T> >(initialCapacity) {}
};

// ------------------------------- MaxHeap ------------------------------------
// Largest element at the root (most-traded symbol, biggest mover).
template <typename T>
class MaxHeap : public BinaryHeap<T, GreaterCmp<T> > {
public:
    explicit MaxHeap(std::size_t initialCapacity = 16)
        : BinaryHeap<T, GreaterCmp<T> >(initialCapacity) {}
};

// --------------------------------- TopK -------------------------------------
// Keeps the K largest items ever offered, using a size-K MIN-heap.
// The root is always the smallest of the current top K, so a new item only
// has to beat the root to get in.  Total cost O(n log k), memory O(k).
template <typename T>
class TopK {
public:
    explicit TopK(std::size_t k) : k_(k), heap_(k == 0 ? 1 : k) {}

    void offer(const T& value) {
        if (k_ == 0) return;
        if (heap_.size() < k_) {
            heap_.push(value);
        } else if (heap_.top() < value) {
            heap_.replaceTop(value);
        }
    }

    std::size_t size() const { return heap_.size(); }
    std::size_t k()    const { return k_; }
    void clear() { heap_.clear(); }

    // Writes the kept items into out[], largest first. `out` must have room
    // for size() items. Does not modify the TopK.
    void toSortedDescending(T* out) const {
        MinHeap<T> copy(heap_);
        std::size_t n = copy.size();
        for (std::size_t i = 0; i < n; ++i) out[n - 1 - i] = copy.pop();
    }

    const MinHeap<T>& heap() const { return heap_; }  // for the X-Ray overlay

private:
    std::size_t k_;
    MinHeap<T>  heap_;
};

#endif  // HEAP_H
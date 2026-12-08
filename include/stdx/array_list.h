#ifndef ARRAY_LIST_H
#define ARRAY_LIST_H

#include <stdx/comparable.h>
#include <stdx/contiguous_container.h>
#include <stdx/equatable.h>
#include <stdx/memory.h>

#include <cstddef>
#include <initializer_list>
#include <type_traits>
#include <utility>

namespace stdx {

/**
 * @brief Dynamic-size array. Elements are stored contiguously, giving O(1) random access and amortized O(1) append.
 * @tparam T            Element type.
 * @tparam Allocator    Allocator type. Defaults to stdx::allocator<T>.
 * @tparam GrowthPolicy Policy controlling how capacity grows on reallocation. Defaults to stdx::doubling_growth.
 */
template <typename T, typename Allocator = stdx::Allocator<T>, typename GrowthPolicy = stdx::DoublingGrowth<>>
class ArrayList : public stdx::ContiguousContainer<ArrayList<T, Allocator, GrowthPolicy>, T>,
                  public stdx::Equatable<ArrayList<T, Allocator, GrowthPolicy>>,
                  public stdx::Comparable<ArrayList<T, Allocator, GrowthPolicy>>
{
  public:
    using iterator = typename ContiguousContainer<ArrayList, T>::iterator;
    using const_iterator = typename ContiguousContainer<ArrayList, T>::const_iterator;
    using reverse_iterator = typename ContiguousContainer<ArrayList, T>::reverse_iterator;
    using const_reverse_iterator = typename ContiguousContainer<ArrayList, T>::const_reverse_iterator;

    using allocator_type = Allocator;
    using pointer = typename std::allocator_traits<Allocator>::pointer;
    using const_pointer = typename std::allocator_traits<Allocator>::const_pointer;

    using growth_type = GrowthPolicy;

    /// @brief Default constructor. Constructs an empty container with no elements and no allocated storage.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ArrayList();

    /// @brief Copy constructor. Constructs a container with a copy of each element in `other`, in the same order.
    /// @details Time:  O(n), where n = other.size()
    ///          Space: O(n)
    /// @param other Container to copy from.
    ArrayList(const ArrayList& other);

    /// @brief Move constructor. Acquires ownership of the elements in `other`; `other` is left in a valid empty state.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @param other Container to move from.
    ArrayList(ArrayList&& other) noexcept;

    /// @brief Constructs an ArrayList containing `count` default inserted T objects.
    /// @details Time:  O(n)
    ///          Space: O(1)
    /// @param count The size of the ArrayList
    ArrayList(std::size_t count);

    /// @brief Constructs an ArrayList with `count` copies of `value`.
    /// @details Time:  O(n)
    ///          Space: O(1)
    /// @param count The size of the ArrayList
    /// @param value The value to initialize elements of the container with
    ArrayList(std::size_t count, const T& value);

    /// @brief Constructs an array_list with contents of the range [`first`, `last`).
    /// @tparam InputIterator Iterator type for `first` and `last`
    /// @param first Iterator defining the start of the range of elements to copy
    /// @param last  Iterator defining the end of the range of elements to copy
    template <typename InputIterator, typename = typename std::enable_if<!std::is_integral<InputIterator>::value>::type>
    ArrayList(InputIterator first, InputIterator last);

    /// @brief Constructs an array_list from an initializer list of elements
    /// @details Time: O(n) where n is the size of the initializer list
    ///          Space: O(1)
    /// @param init Initializer list to initialize the elements of the container with
    ArrayList(std::initializer_list<T> init);

    /// @brief Destructor. Destroys all elements and releases allocated memory.
    /// @details Time:  O(n), where n = size()
    ///          Space: O(1)
    ~ArrayList();

    /// @brief Copy assignment operator. Replaces the contents with a copy of `other`.
    /// @details Time:  O(n), where n = max(size(), other.size())
    ///          Space: O(n) if reallocation is required; O(1) otherwise
    /// @param other Container to copy from.
    /// @return Reference to this container.
    ArrayList& operator=(const ArrayList& other);

    /// @brief Move assignment operator. Replaces the contents by acquiring the elements of `other`.
    /// @details Time:  O(1) when allocators are equal or POCMA is true; O(n) otherwise, where n = other.size()
    ///          Space: O(1)
    ///          noexcept when the buffer-steal path is guaranteed (POCMA, or an always-equal allocator type);
    ///          the element-wise fallback may allocate and move elements, either of which can throw.
    /// @param other Container to move from.
    /// @return Reference to this container.
    ArrayList& operator=(ArrayList&& other) noexcept(
        std::allocator_traits<Allocator>::propagate_on_container_move_assignment::value ||
        internal::AllocIsAlwaysEqual<Allocator>::type::value);

    /// @brief Replaces the contents of the container.
    /// @details Time: o(n) where n == count
    ///          Space: TODO
    /// @param count The new size of the container
    /// @param value The value to initialize elements of the container with
    void assign(std::size_t count, const T& value);

    /// @brief Replaces the contents with copies of those in the range [first, last).
    /// @details Time: O(n) where n is the distance between `first` and `last`
    ///          Space: TODO
    ///          If either argument is an iterator into *this, the behavior is undefined.
    /// @tparam InputIt Iterator type
    /// @param first first iterator defining the source range of elements to copy
    /// @param last  last iterator defining the source range of elements to copy
    template <class InputIt>
    void assign(InputIt first, InputIt last);

    /// @brief Returns the allocator associated with the container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return The associated allocator.
    allocator_type getAllocator() const noexcept
    {
        return m_alloc;
    }

    /// @brief Returns the growth policy associated with the container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return The associated growth policy.
    growth_type getGrowthPolicy() const noexcept
    {
        return m_growth;
    }

    // ==========================
    // ===== Element Access =====
    // ==========================

    /// @brief Returns a pointer to the underlying array serving as element storage.
    /// @details The pointer is such that range [data(), data() + size()) is always a valid range.
    ///          If the ArrayList is empty, data() is not dereferenceable.
    ///          Time:  O(1)
    ///          Space: O(1)
    /// @return Pointer to the underlying element storage. For non-empty containers, the returned pointer compares equal
    ///         to the address of the first element.
    T* data()
    {
        return m_data;
    }

    /// @brief Returns a pointer to the underlying array serving as element storage.
    /// @details The pointer is such that range [data(), data() + size()) is always a valid range.
    ///          If the array is empty, data() is not dereferenceable.
    ///          Time:  O(1)
    ///          Space: O(1)
    /// @return Pointer to the underlying element storage. For non-empty containers, the returned pointer compares equal
    ///         to the address of the first element.
    const T* data() const
    {
        return m_data;
    }

    // ====================
    // ===== Capacity =====
    // ====================

    /// @brief Returns the number of elements in the container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return The number of elements in the container.
    std::size_t size() const noexcept
    {
        return m_size;
    }

    /// @brief Returns the number of elements the container can hold without reallocating.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return Current allocated capacity in number of elements.
    std::size_t capacity() const
    {
        return m_capacity;
    }

    /// @brief Requests that the array_list capacity be at least enough to contain `n` elements.
    /// @details Time:  O(n) — moves all existing elements if reallocation occurs
    ///          Space: O(n) — allocates a new buffer of size n when growing
    ///          If n is greater than the current array_list capacity, the function causes the container to reallocate
    ///          its storage increasing its capacity to n (or greater). In all other cases, the function call does not
    ///          cause a reallocation and the array_list capacity is not affected. Invalidates all iterators and
    ///          references if reallocation occurs.
    /// @param n Minimum required capacity.
    void reserve(std::size_t n);

    /// @brief Requests the removal of unused capacity by reallocating the buffer to exactly size() elements. No-op if
    /// capacity() == size().
    /// @details Time:  O(n) — moves all existing elements if reallocation occurs
    ///          Space: O(n) — allocates a new buffer of size size() when shrinking
    ///          Invalidates all iterators and references if reallocation occurs.
    void shrinkToFit();

    // ===================
    // ==== Modifiers ====
    // ===================

    /// @brief Appends a copy of `val` to the end of the container. Reallocates if size() == capacity().
    /// @details Time:  O(1) amortized — O(n) on reallocation
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs.
    /// @param val Value to copy-construct into the new element.
    void pushBack(const T& val)
    {
        return emplaceBack(val);
    }

    /// @brief Appends `val` to the end of the container by moving it. Reallocates if size() == capacity().
    /// @details Time:  O(1) amortized — O(n) on reallocation
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs.
    /// @param val Value to move-construct into the new element.
    void pushBack(T&& val)
    {
        return emplaceBack(std::move(val));
    }

    /// @brief Constructs an element in-place at the end of the container, forwarding `args` to T's constructor.
    /// @details Time:  O(1) amortized — O(n) on reallocation
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs.
    /// @param args Arguments to forward to the constructor of T.
    template <typename... Args>
    void emplaceBack(Args&&... args);

    /// @brief Removes the last element. Behavior is undefined if the container is empty.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Invalidates the end() iterator and any reference to the last element.
    void popBack();

    /// @brief Inserts a copy of `value` before `pos`. Reallocates if size() == capacity().
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos onward.
    /// @param pos Iterator before which the element is inserted. May be end().
    /// @param value Value to copy-construct into the new element.
    /// @return Iterator to the inserted element.
    iterator insert(const_iterator pos, const T& value)
    {
        return emplace(pos, value);
    }

    /// @brief Inserts `value` before `pos` by moving it. Reallocates if size() == capacity().
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos onward.
    /// @param pos Iterator before which the element is inserted. May be end().
    /// @param value Value to move-construct into the new element.
    /// @return Iterator to the inserted element.
    iterator insert(const_iterator pos, T&& value)
    {
        return emplace(pos, std::move(value));
    }

    /// @brief Inserts `count` copies of `value` before `pos`. Reallocates if size() + count > capacity().
    /// @details Time:  O(n + count) — shifts elements after pos to make room, then fills the gap; O(n + count) on
    ///          reallocation, moving each existing element exactly once
    ///          Space: O(1) amortized — O(n + count) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos
    ///          onward. Does nothing and returns an iterator to pos if count == 0.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param count Number of copies of `value` to insert.
    /// @param value Value to copy-construct into each new element.
    /// @return Iterator to the first inserted element, or to pos if count == 0.
    iterator insert(const_iterator pos, std::size_t count, const T& value);

    /// @brief Inserts copies of the elements in [`first`, `last`) before `pos`. Reallocates if size() + distance(first,
    /// last) > capacity().
    /// @details Time:  O(n + m) — shifts elements after pos to make room, then fills the gap; O(n + m) on
    ///          reallocation, moving each existing element exactly once, where m is the distance between first and
    ///          last
    ///          Space: O(1) amortized — O(n + m) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos
    ///          onward. Does nothing and returns an iterator to pos if first == last. If first or last is an
    ///          iterator into *this, the behavior is undefined.
    /// @tparam InputIt Iterator type.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param first Iterator to the first element to copy.
    /// @param last  Iterator past the last element to copy.
    /// @return Iterator to the first inserted element, or to pos if first == last.
    template <class InputIt, typename = typename std::enable_if<!std::is_integral<InputIt>::value>::type>
    iterator insert(const_iterator pos, InputIt first, InputIt last);

    /// @brief Inserts copies of the elements of `ilist` before `pos`. Reallocates if size() + ilist.size() >
    /// capacity().
    /// @details Time:  O(n + ilist.size()) — shifts elements after pos to make room, then fills the gap; O(n +
    ///          ilist.size()) on reallocation, moving each existing element exactly once
    ///          Space: O(1) amortized — O(n + ilist.size()) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos
    ///          onward.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param ilist Initializer list of elements to copy.
    /// @return Iterator to the first inserted element, or to pos if ilist is empty.
    iterator insert(const_iterator pos, std::initializer_list<T> ilist)
    {
        return insert(pos, ilist.begin(), ilist.end());
    }

    /// @brief Constructs an element in-place before `pos`, forwarding `args` to T's constructor.
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) amortized — O(n) on reallocation
    ///          Invalidates all iterators and references if reallocation occurs; otherwise invalidates from pos onward.
    /// @param pos Iterator before which the element is constructed. May be end().
    /// @param args Arguments to forward to the constructor of T.
    /// @return Iterator to the emplaced element.
    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args);

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count; O(n) where n is the current
    /// size on reallocation;
    ///          Space: O(1); O(n) on reallocation;
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional default-inserted elements are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @param count new size of the container
    void resize(std::size_t count)
    {
        resizeImpl(count);
    }

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count; O(n) where n is the current
    /// size on reallocation;
    ///          Space: O(1); O(n) on reallocation;
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional copies of value are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @param count new size of the container
    /// @param value the value to initialize the new elements with
    void resize(std::size_t count, const T& value)
    {
        resizeImpl(count, value);
    }

    /// @brief Swaps the contents of this container with `other`. Iterators remain valid but now refer to the other
    /// container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          noexcept when POCS is true or the allocator type is always-equal; otherwise swapping containers
    ///          with unequal allocators is undefined behavior, matching std::vector.
    /// @param other Container to swap with.
    void swap(ArrayList& other) noexcept(std::allocator_traits<Allocator>::propagate_on_container_swap::value ||
                                         internal::AllocIsAlwaysEqual<Allocator>::type::value);

    /// @brief Destroys all elements. size() becomes zero; capacity() is unchanged.
    /// @details Time:  O(n) — destructs each element
    ///          Space: O(1)
    ///          Invalidates all iterators and references to elements.
    void clear();

  private:
    /// @brief Current number of elements stored in the container
    std::size_t m_size;

    /// @brief Pointer to underlying array of elements
    T* m_data;

    /// @brief Size of the allocated storage capacity
    std::size_t m_capacity;

    /// @brief Allocator for this array_list
    allocator_type m_alloc;

    /// @brief Growth policy for this data structure
    growth_type m_growth;

    /// @brief Constructs a T at `location` from `args`.
    /// @param location Raw storage to construct into.
    /// @param args     Arguments forwarded to T's constructor. Pass nothing for T's default constructor
    template <typename... Args>
    void construct(T* location, Args&&... args)
    {
        std::allocator_traits<Allocator>::construct(m_alloc, location, std::forward<Args>(args)...);
    }

    /// @brief Destroys the T at `location`.
    /// @param location Pointer to the live object to destroy.
    void destroy(T* location)
    {
        std::allocator_traits<Allocator>::destroy(m_alloc, location);
    }

    /// @brief Moves the elements of the current data buffer into `newData`, then reassigns `m_data`.
    /// @details Time:  O(n) — moves all existing elements into the new buffer
    ///          Space: O(1)
    ///          Optionally leaves a `gapWidth` wide gap at `gapIndex` untouched for the caller to fill (for insert
    ///          functions).
    /// @param newData Destination buffer. Raw storage for at least m_size + gapWidth elements.
    /// @param gapIndex   Start of the gap left untouched in `newData`. Default 0 to leave no gap.
    /// @param gapWidth   Width of the gap.
    void moveToNewBuffer(T* newData, std::size_t gapIndex = 0, std::size_t gapWidth = 0);

    /// @brief Allocates a buffer of `new_capacity` elements, moves all existing elements into it, and releases the old
    /// buffer.
    /// @details Time:  O(n) — moves all existing elements into the new buffer
    ///          Space: O(n) — allocates a new buffer of new_capacity elements
    ///          Uses std::move_if_noexcept, so elements are copied if T's move constructor may throw.
    ///          Updates m_data and m_capacity; m_size is unchanged.
    ///          Invalidates all iterators and references.
    /// @param newCapacity Target size of the new buffer. Must be >= size().
    void realloc(std::size_t newCapacity);

    /// @brief Performs copy construct logic filling this container with elements from the provided range.
    /// @details Time: O(n)
    ///          Space: TODO
    ///          Assumes the container is empty as a precondition.
    /// @tparam InputIt Iterator type
    /// @param first first iterator defining the source range of elements to copy
    /// @param last  last iterator defining the source range of elements to copy
    /// @param size  The size of the range. Need to ensure sufficient capacity.
    template <class InputIt>
    void copyConstructRange(InputIt first, InputIt last, std::size_t size);

    /// @brief Performs copy construct logic filling this container with `count` copies of T(args...)
    /// @details Time: O(n)
    ///          Space: TODO
    ///          Assumes the container is empty as a precondition.
    /// @tparam InputIt Iterator type
    /// @param count Number of elements to copy (the size of the constructed ArrayList)
    /// @param args  Arguments to forward to the constructor of T. Pass nothing for T's default constructor.
    template <typename... Args>
    void copyConstructValue(std::size_t count, Args&&... args);

    /// @brief Reallocating insert: grows the buffer and constructs `count` new elements at `index` in a single pass,
    /// each one forwarding `args` to T's constructor.
    /// @details Time:  O(n + count) — allocates a new buffer, constructs count elements, and moves all existing
    /// elements exactly once
    ///          Space: O(n + count) — allocates a new buffer sized by the growth policy
    ///          Each existing element is moved exactly once (no separate grow-then-shift). The new elements are
    ///          constructed first, so a throwing T constructor leaves the container unchanged. `args` is forwarded
    ///          to T's constructor once per new element, so callers only pass `count > 1` with arguments (e.g. a
    ///          `const T&`) that are safe to reuse across multiple constructions.
    ///          Invalidates all iterators and references.
    /// @param index Position at which the new elements are constructed (0..m_size).
    /// @param count Number of elements to construct. Must be > 0.
    /// @param args  Arguments forwarded to T's constructor for each new element.
    /// @return Iterator to the first newly constructed element.
    template <typename... Args>
    iterator emplaceRealloc(std::size_t index, std::size_t count, Args&&... args);

    /// @brief Reallocating insert: grows the buffer and copy-constructs `count` new elements at `index` from the
    /// range starting at `first`, in a single pass.
    /// @details Time:  O(n + count) — allocates a new buffer, copy-constructs count elements, and moves all existing
    /// elements exactly once
    ///          Space: O(n + count) — allocates a new buffer sized by the growth policy
    ///          The new elements are constructed first, so a throwing T constructor or InputIt operation leaves the
    ///          container unchanged.
    ///          Invalidates all iterators and references.
    /// @tparam InputIt Iterator type.
    /// @param index Position at which the new elements are constructed (0..m_size).
    /// @param count Number of elements to construct. Must be > 0.
    /// @param first Iterator to the first element to copy; advanced `count` times.
    /// @return Iterator to the first newly constructed element.
    template <typename InputIt>
    iterator insertRangeRealloc(std::size_t index, std::size_t count, InputIt first);

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count; O(n) where n is the current
    /// size on reallocation;
    ///          Space: O(1); O(n) on reallocation;
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional copies of value are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @param count new size of the container
    /// @param value the value to initialize the new elements with; leave blank for default initialization;
    template <typename... Args>
    void resizeImpl(std::size_t count, Args&&... args);
};

/// region - array_list Inline Implementation ///
template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList()
    : ContiguousContainer<ArrayList, T>()
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc()
    , m_growth()
{
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(const ArrayList<T, Allocator, GrowthPolicy>& other)
    : ContiguousContainer<ArrayList, T>(other)
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc(other.m_alloc)
    , m_growth(other.m_growth)
{
    copyConstructRange(other.begin(), other.end(), other.m_size);
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(ArrayList<T, Allocator, GrowthPolicy>&& other) noexcept
    : ContiguousContainer<ArrayList, T>(std::move(other))
    , m_size(other.m_size)
    , m_data(other.m_data)
    , m_capacity(other.m_capacity)
    , m_alloc(std::move(other.m_alloc))
    , m_growth(std::move(other.m_growth))
{
    other.m_size = 0;
    other.m_data = nullptr;
    other.m_capacity = 0;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(std::size_t count)
    : ContiguousContainer<ArrayList, T>()
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc()
    , m_growth()
{
    copyConstructValue(count); // Fill the buffer with default T's
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(std::size_t count, const T& value)
    : ContiguousContainer<ArrayList, T>()
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc()
    , m_growth()
{
    copyConstructValue(count, value); // Fill the buffer with count copies of value
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename InputIterator, typename>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(InputIterator first, InputIterator last)
    : ContiguousContainer<ArrayList, T>()
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc()
    , m_growth()
{
    copyConstructRange(first, last, std::distance(first, last)); // fill the buffer with copies of [first, last)
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::ArrayList(std::initializer_list<T> init)
    : ContiguousContainer<ArrayList, T>()
    , m_size(0)
    , m_data(nullptr)
    , m_capacity(0)
    , m_alloc()
    , m_growth()
{
    copyConstructRange(init.begin(), init.end(), init.size()); // fill buffer with copies of init list elements
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>::~ArrayList()
{
    clear();
    std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>& ArrayList<T, Allocator, GrowthPolicy>::operator=(
    const ArrayList<T, Allocator, GrowthPolicy>& other)
{
    if (this == &other)
    {
        return *this;
    }

    if (std::allocator_traits<Allocator>::propagate_on_container_copy_assignment::value)
    {
        // Allocator should be copied. Need to deallocate our own memory and reallocate with a copy of other's
        // allocator.
        clear();
        std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);
        m_capacity = 0;
        m_alloc = other.m_alloc;
    }

    // Grow capacity to at least the size of other if needed
    if (m_capacity < other.m_size)
    {
        realloc(m_growth(m_capacity, other.m_size));
    }

    // Assign elements from other
    namespace icc = internal::contiguous_container;
    icc::assignCopyFromRange(m_alloc, *this, other.begin(), other.m_size);

    m_size = other.m_size;
    return *this;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline ArrayList<T, Allocator, GrowthPolicy>& ArrayList<T, Allocator, GrowthPolicy>::operator=(
    ArrayList<T, Allocator, GrowthPolicy>&&
        other) noexcept(std::allocator_traits<Allocator>::propagate_on_container_move_assignment::value ||
                        internal::AllocIsAlwaysEqual<Allocator>::type::value)
{
    if (this == &other)
    {
        return *this;
    }

    constexpr bool POCMA = std::allocator_traits<Allocator>::propagate_on_container_move_assignment::value;
    if (POCMA || m_alloc == other.m_alloc)
    {
        // Either our allocator and the memory our allocator allocates need to stay together (if POCMA) OR allocators
        // are equal Its safe to steal other's buffer and deallocate our own
        clear();
        std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);

        if (POCMA)
        {
            m_alloc = std::move(other.m_alloc);
        }

        m_data = other.m_data;
        m_capacity = other.m_capacity;
        other.m_data = nullptr;
        other.m_capacity = 0;
    }
    else
    {
        // POCMA false AND allocators are not equal
        // We must perform element-wise move into own storage, O(n)
        if (m_capacity < other.m_size)
        {
            realloc(m_growth(m_capacity, other.m_size));
        }

        // Assign elements from other. Other keeps its (now empty) buffer: only its own
        // allocator may deallocate it, which happens in other's destructor.
        namespace icc = internal::contiguous_container;
        icc::assignMove(m_alloc, *this, other.m_alloc, other);
    }

    m_size = other.m_size;
    other.m_size = 0;
    return *this;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::assign(std::size_t count, const T& value)
{
    if (m_capacity < count)
    {
        clear();
        realloc(m_growth(m_capacity, count));
    }

    namespace icc = internal::contiguous_container;
    icc::assignCopyFromValue(m_alloc, *this, count, value);

    m_size = count;
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <class InputIt>
inline void ArrayList<T, Allocator, GrowthPolicy>::assign(InputIt first, InputIt last)
{
    const std::size_t COUNT = std::distance(first, last);
    if (m_capacity < COUNT)
    {
        clear();
        realloc(m_growth(m_capacity, COUNT));
    }

    namespace icc = internal::contiguous_container;
    icc::assignCopyFromRange(m_alloc, *this, first, COUNT);

    m_size = COUNT;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::reserve(std::size_t n)
{
    if (m_capacity < n)
    {
        realloc(m_growth(m_capacity, n));
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::shrinkToFit()
{
    if (m_capacity > m_size)
    {
        realloc(m_size);
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename... Args>
inline void ArrayList<T, Allocator, GrowthPolicy>::emplaceBack(Args&&... args)
{
    if (m_size == m_capacity)
    {
        realloc(m_growth(m_capacity, m_size + 1));
    }

    construct(m_data + m_size, std::forward<Args>(args)...);
    ++m_size;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::popBack()
{
    destroy(m_data + --m_size);
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename... Args>
inline typename ArrayList<T, Allocator, GrowthPolicy>::iterator ArrayList<T, Allocator, GrowthPolicy>::emplace(
    const_iterator pos, Args&&... args)
{
    const std::size_t INDEX = static_cast<std::size_t>(pos - m_data);
    if (m_size == m_capacity)
    {
        return emplaceRealloc(INDEX, 1, std::forward<Args>(args)...);
    }

    namespace icc = internal::contiguous_container;
    T* emplacedElement = icc::emplaceAt(m_alloc, *this, INDEX, std::forward<Args>(args)...);
    ++m_size;
    return emplacedElement;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline typename ArrayList<T, Allocator, GrowthPolicy>::iterator ArrayList<T, Allocator, GrowthPolicy>::insert(
    const_iterator pos, std::size_t count, const T& value)
{
    const std::size_t INDEX = static_cast<std::size_t>(pos - m_data);
    if (count == 0)
    {
        return m_data + INDEX;
    }

    if (m_size + count > m_capacity)
    {
        return emplaceRealloc(INDEX, count, value);
    }

    // Copy value before shifting in case it aliases an element the shift is about to move.
    const T VALUE_COPY(value);

    namespace icc = internal::contiguous_container;
    T* insertedElement = icc::insertFill(m_alloc, *this, INDEX, count, VALUE_COPY);
    m_size += count;
    return insertedElement;
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <class InputIt, typename>
inline typename ArrayList<T, Allocator, GrowthPolicy>::iterator ArrayList<T, Allocator, GrowthPolicy>::insert(
    const_iterator pos, InputIt first, InputIt last)
{
    const std::size_t INDEX = static_cast<std::size_t>(pos - m_data);
    const std::size_t COUNT = static_cast<std::size_t>(std::distance(first, last));
    if (COUNT == 0)
    {
        return m_data + INDEX;
    }

    if (m_size + COUNT > m_capacity)
    {
        return insertRangeRealloc(INDEX, COUNT, first);
    }

    namespace icc = internal::contiguous_container;
    T* insertedElement = icc::insertRange(m_alloc, *this, INDEX, COUNT, first);
    m_size += COUNT;
    return insertedElement;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::swap(ArrayList<T, Allocator, GrowthPolicy>& other) noexcept(
    std::allocator_traits<Allocator>::propagate_on_container_swap::value ||
    internal::AllocIsAlwaysEqual<Allocator>::type::value)
{
    // Always swap storage: each pointer/size/capacity pair must travel together.
    T* tempData = other.m_data;
    std::size_t tempSize = other.m_size;
    std::size_t tempCapacity = other.m_capacity;

    other.m_data = m_data;
    other.m_size = m_size;
    other.m_capacity = m_capacity;

    m_data = tempData;
    m_size = tempSize;
    m_capacity = tempCapacity;

    // Swap allocators when POCS is true so each allocator stays paired with the memory it owns.
    if (std::allocator_traits<Allocator>::propagate_on_container_swap::value)
    {
        using std::swap; // allows compiler to check allocator's own namespace via ADL first, then falls back to
                         // std::swap if needed
        swap(m_alloc, other.m_alloc);
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::clear()
{
    while (m_size > 0)
    {
        popBack();
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::moveToNewBuffer(T* newData, std::size_t gapIndex,
                                                                   std::size_t gapWidth)
{
    // if (std::is_nothrow_move_constructible_v<T>::value)
    // {
    // }

    std::size_t i = 0;
    for (; i < gapIndex; ++i)
    {
        construct(newData + i, std::move_if_noexcept(m_data[i]));
        destroy(m_data + i);
    }
    for (; i < m_size; ++i)
    {
        construct(newData + i + gapWidth, std::move_if_noexcept(m_data[i]));
        destroy(m_data + i);
    }

    // Deallocate old memory (m_data) and update m_data with the new buffer
    std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);
    m_data = newData;
}

template <typename T, typename Allocator, typename GrowthPolicy>
inline void ArrayList<T, Allocator, GrowthPolicy>::realloc(std::size_t newCapacity)
{
    T* newData = std::allocator_traits<Allocator>::allocate(m_alloc, newCapacity);

    try
    {
        // Copy/move container contents to new memory (newData)
        moveToNewBuffer(newData);
    }
    catch (...)
    {
        std::allocator_traits<Allocator>::deallocate(m_alloc, newData, newCapacity);
        throw;
    }

    // Update capacity
    m_capacity = newCapacity;
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <class InputIt>
void ArrayList<T, Allocator, GrowthPolicy>::copyConstructRange(InputIt first, InputIt last, std::size_t size)
{
    // Grow capacity to at least the size of the range
    if (m_capacity < size)
    {
        realloc(m_growth(m_capacity, size));
    }

    try
    {
        // Fill the buffer with T objects
        for (; first != last; ++first, ++m_size)
        {
            construct(m_data + m_size, *first);
        }
    }
    catch (...)
    {
        // T's constructor threw an exception.
        // deallocate constructed elements and the internal buffer
        clear();
        std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);
        throw;
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename... Args>
void ArrayList<T, Allocator, GrowthPolicy>::copyConstructValue(std::size_t count, Args&&... args)
{
    // Grow capacity to at least desired count
    if (m_capacity < count)
    {
        realloc(m_growth(m_capacity, count));
    }

    try
    {
        // Fill the buffer with count T objects
        for (; m_size < count; ++m_size)
        {
            construct(m_data + m_size, std::forward<Args>(args)...);
        }
    }
    catch (...)
    {
        // T's constructor threw an exception.
        // deallocate constructed elements and the internal buffer
        clear();
        std::allocator_traits<Allocator>::deallocate(m_alloc, m_data, m_capacity);
        throw;
    }
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename... Args>
inline typename ArrayList<T, Allocator, GrowthPolicy>::iterator ArrayList<T, Allocator, GrowthPolicy>::emplaceRealloc(
    std::size_t index, std::size_t count, Args&&... args)
{
    const std::size_t NEW_CAPACITY = m_growth(m_capacity, m_size + count);
    T* newData = std::allocator_traits<Allocator>::allocate(m_alloc, NEW_CAPACITY);

    // Construct the new elements first so a throwing T constructor leaves *this unchanged.
    std::size_t constructed = 0;
    try
    {
        for (; constructed < count; ++constructed)
        {
            construct(newData + index + constructed, std::forward<Args>(args)...);
        }
    }
    catch (...)
    {
        for (std::size_t i = 0; i < constructed; ++i)
        {
            destroy(newData + index + i);
        }
        std::allocator_traits<Allocator>::deallocate(m_alloc, newData, NEW_CAPACITY);
        throw;
    }

    // Copy/move container contents to new memory (newData), ignoring the inserted elements
    moveToNewBuffer(newData, index, count);

    // Update capacity and size
    m_capacity = NEW_CAPACITY;
    m_size += count;
    return iterator(m_data + index);
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename InputIt>
inline typename ArrayList<T, Allocator, GrowthPolicy>::iterator ArrayList<
    T, Allocator, GrowthPolicy>::insertRangeRealloc(std::size_t index, std::size_t count, InputIt first)
{
    const std::size_t NEW_CAPACITY = m_growth(m_capacity, m_size + count);
    T* newData = std::allocator_traits<Allocator>::allocate(m_alloc, NEW_CAPACITY);

    // Construct the new elements first so a throwing T constructor or InputIt operation leaves *this unchanged.
    std::size_t constructed = 0;
    try
    {
        for (; constructed < count; ++constructed, ++first)
        {
            construct(newData + index + constructed, *first);
        }
    }
    catch (...)
    {
        for (std::size_t i = 0; i < constructed; ++i)
        {
            destroy(newData + index + i);
        }
        std::allocator_traits<Allocator>::deallocate(m_alloc, newData, NEW_CAPACITY);
        throw;
    }

    // Copy/move container contents to new memory (newData), ignoring the inserted elements
    moveToNewBuffer(newData, index, count);

    // Update capacity and size
    m_capacity = NEW_CAPACITY;
    m_size += count;
    return iterator(m_data + index);
}

template <typename T, typename Allocator, typename GrowthPolicy>
template <typename... Args>
inline void ArrayList<T, Allocator, GrowthPolicy>::resizeImpl(std::size_t count, Args&&... args)
{
    if (count > m_capacity)
    {
        realloc(m_growth(m_capacity, count));
    }

    namespace icc = internal::contiguous_container;
    icc::resize(m_alloc, *this, count, std::forward<Args>(args)...);
    m_size = count;
}

/// endregion - array_list Inline Implementation ///

} // namespace stdx

#endif

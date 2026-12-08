#ifndef FIXED_ARRAY_LIST_H
#define FIXED_ARRAY_LIST_H

#include "stdx/internal/internal_contiguous_container.h"
#include <initializer_list>
#include <stdx/comparable.h>
#include <stdx/contiguous_container.h>
#include <stdx/equatable.h>
#include <stdx/memory.h>

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace stdx {

/**
 * @brief Fixed-capacity array list. Elements are stored contiguously in a stack-allocated buffer, giving O(1) random
 * access and O(1) append up to N elements.
 * @details The capacity is fixed at N elements at compile time. No heap memory is ever allocated or freed.
 *          All operations that would exceed the capacity throw std::length_error.
 * @tparam T Element type.
 * @tparam N Maximum number of elements the container can hold.
 */
template <typename T, std::size_t N>
class FixedArrayList : public stdx::ContiguousContainer<FixedArrayList<T, N>, T>,
                       public stdx::Equatable<FixedArrayList<T, N>>,
                       public stdx::Comparable<FixedArrayList<T, N>>
{
  public:
    using size_type = typename Container<FixedArrayList, T>::size_type;
    using reference = typename Container<FixedArrayList, T>::reference;
    using const_reference = typename Container<FixedArrayList, T>::const_reference;

    using iterator = typename ContiguousContainer<FixedArrayList, T>::iterator;
    using const_iterator = typename ContiguousContainer<FixedArrayList, T>::const_iterator;
    using reverse_iterator = typename ContiguousContainer<FixedArrayList, T>::reverse_iterator;
    using const_reverse_iterator = typename ContiguousContainer<FixedArrayList, T>::const_reverse_iterator;

    /// @brief Default constructor. Constructs an empty container; no elements are live but the internal buffer is
    /// ready.
    /// @details Time:  O(1)
    ///          Space: O(1) — N * sizeof(T) bytes are always reserved on the stack regardless of element count
    FixedArrayList();

    /// @brief Copy constructor. Constructs a container with a copy of each element in `other`, in the same order.
    /// @details Time:  O(n), where n = other.size()
    ///          Space: O(1)
    /// @param other Container to copy from.
    FixedArrayList(const FixedArrayList& other);

    /// @brief Move constructor. Moves each element individually from `other`; the buffer cannot be transferred.
    ///        `other` is left in a valid empty state after the operation.
    /// @details Time:  O(n), where n = other.size() — elements are moved one-by-one since each object owns its own
    /// stack buffer
    ///          Space: O(1)
    ///          noexcept when T is nothrow move constructible, since every element is moved individually.
    /// @param other Container to move from.
    FixedArrayList(FixedArrayList&& other) noexcept(std::is_nothrow_move_constructible<T>::value);

    /// @brief Constructs a FixedArrayList containing `count` default inserted T objects.
    /// @details Time:  O(n)
    ///          Space: O(1)
    /// @param count The size of the ArrayList
    FixedArrayList(std::size_t count);

    /// @brief Constructs a FixedArrayList with `count` copies of `value`.
    /// @details Time:  O(n)
    ///          Space: O(1)
    /// @param count The size of the ArrayList
    /// @param value The value to initialize elements of the container with
    FixedArrayList(std::size_t count, const T& value);

    /// @brief Constructs a FixedArrayList with contents of the range [`first`, `last`).
    /// @tparam InputIterator Iterator type for `first` and `last`
    /// @param first Iterator defining the start of the range of elements to copy
    /// @param last  Iterator defining the end of the range of elements to copy
    template <typename InputIterator,
              typename = typename std::enable_if<!std::is_integral<InputIterator>::value>::type>
    FixedArrayList(InputIterator first, InputIterator last);

    /// @brief Constructs a FixedArrayList from an initializer list of elements
    /// @details Time: O(n) where n is the size of the initializer list
    ///          Space: O(1)
    /// @param init Initializer list to initialize the elements of the container with
    /// @exception std::length_error If init.size() > N.
    FixedArrayList(std::initializer_list<T> init);

    /// @brief Destructor. Destroys all live elements; the stack buffer is reclaimed with the object.
    /// @details Time:  O(n), where n = size()
    ///          Space: O(1)
    ~FixedArrayList();

    /// @brief Copy assignment operator. Replaces the contents with a copy of `other`.
    /// @details Time:  O(n), where n = max(size(), other.size())
    ///          Space: O(1) — no allocation is performed
    /// @param other Container to copy from.
    /// @return Reference to this container.
    FixedArrayList& operator=(const FixedArrayList& other);

    /// @brief Move assignment operator. Replaces the contents by moving each element from `other` into this container's
    /// buffer.
    ///        `other` is left in a valid empty state after the operation.
    /// @details Time:  O(n), where n = other.size() — elements are moved one-by-one since each object owns its own
    /// stack buffer
    ///          Space: O(1) — no allocation is performed
    ///          noexcept when T is nothrow move constructible and assignable: elements are move-assigned into
    ///          live slots and move-constructed into the remaining raw slots.
    /// @param other Container to move from.
    /// @return Reference to this container.
    FixedArrayList& operator=(FixedArrayList&& other) noexcept(std::is_nothrow_move_assignable<T>::value &&
                                                               std::is_nothrow_move_constructible<T>::value);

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
        return reinterpret_cast<T*>(m_data);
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
        return reinterpret_cast<const T*>(m_data);
    }

    // ====================
    // ===== Capacity =====
    // ====================

    /// @brief Returns the number of elements in the container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return The number of elements in the container.
    size_type size() const noexcept
    {
        return m_size;
    }

    /// @brief Returns the maximum number of elements this container can hold. Always equal to N.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Overrides container::max_size() to reflect the compile-time fixed limit.
    /// @return N — the compile-time fixed capacity.
    size_type constexpr maxSize() const noexcept
    {
        return static_cast<size_type>(N);
    }

    /// @brief Returns the number of elements this container can hold without throwing. Always equal to N.
    /// @details Time:  O(1)
    ///          Space: O(1)
    /// @return N — the compile-time fixed capacity.
    size_type constexpr capacity() const noexcept
    {
        return static_cast<size_type>(N);
    }

    // ===================
    // ==== Modifiers ====
    // ===================

    /// @brief Appends a copy of `val` to the end of the container.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Invalidates the end() iterator.
    /// @param val Value to copy-construct into the new element.
    /// @exception std::length_error If size() == N.
    void pushBack(const_reference val)
    {
        return emplaceBack(val);
    }

    /// @brief Appends `val` to the end of the container by moving it.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Invalidates the end() iterator.
    /// @param val Value to move-construct into the new element.
    /// @exception std::length_error If size() == N.
    void pushBack(T&& val)
    {
        return emplaceBack(std::move(val));
    }

    /// @brief Constructs an element in-place at the end of the container, forwarding `args` to T's constructor.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Invalidates the end() iterator.
    /// @param args Arguments to forward to the constructor of T.
    /// @exception std::length_error If size() == N.
    template <typename... Args>
    void emplaceBack(Args&&... args);

    /// @brief Removes the last element.
    /// @details Time:  O(1)
    ///          Space: O(1)
    ///          Invalidates the end() iterator and any reference to the last element.
    void popBack();

    /// @brief Inserts a copy of `value` before `pos`, shifting elements after `pos` to the right.
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward.
    /// @param pos Iterator before which the element is inserted. May be end().
    /// @param value Value to copy-construct into the new element.
    /// @return Iterator to the inserted element.
    /// @exception std::length_error If size() == N.
    iterator insert(const_iterator pos, const T& value)
    {
        return emplace(pos, value);
    }

    /// @brief Inserts `value` before `pos` by moving it, shifting elements after `pos` to the right.
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward.
    /// @param pos Iterator before which the element is inserted. May be end().
    /// @param value Value to move-construct into the new element.
    /// @return Iterator to the inserted element.
    /// @exception std::length_error If size() == N.
    iterator insert(const_iterator pos, T&& value)
    {
        return emplace(pos, std::move(value));
    }

    /// @brief Inserts `count` copies of `value` before `pos`, shifting elements after `pos` to the right.
    /// @details Time:  O(n + count) — shifts elements after pos to make room, then fills the gap
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward. Does nothing and returns an iterator to pos if
    ///          count == 0.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param count Number of copies of `value` to insert.
    /// @param value Value to copy-construct into each new element.
    /// @return Iterator to the first inserted element, or to pos if count == 0.
    /// @exception std::length_error If size() + count > N.
    iterator insert(const_iterator pos, std::size_t count, const T& value);

    /// @brief Inserts copies of the elements in [`first`, `last`) before `pos`, shifting elements after `pos` to the
    ///        right.
    /// @details Time:  O(n + m) — shifts elements after pos to make room, then fills the gap, where m is the
    ///          distance between first and last
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward. Does nothing and returns an iterator to pos if
    ///          first == last. If first or last is an iterator into *this, the behavior is undefined.
    /// @tparam InputIt Iterator type.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param first Iterator to the first element to copy.
    /// @param last  Iterator past the last element to copy.
    /// @return Iterator to the first inserted element, or to pos if first == last.
    /// @exception std::length_error If size() + distance(first, last) > N.
    template <class InputIt, typename = typename std::enable_if<!std::is_integral<InputIt>::value>::type>
    iterator insert(const_iterator pos, InputIt first, InputIt last);

    /// @brief Inserts copies of the elements of `ilist` before `pos`, shifting elements after `pos` to the right.
    /// @details Time:  O(n + ilist.size()) — shifts elements after pos to make room, then fills the gap
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward.
    /// @param pos   Iterator before which the elements are inserted. May be end().
    /// @param ilist Initializer list of elements to copy.
    /// @return Iterator to the first inserted element, or to pos if ilist is empty.
    /// @exception std::length_error If size() + ilist.size() > N.
    iterator insert(const_iterator pos, std::initializer_list<T> ilist)
    {
        return insert(pos, ilist.begin(), ilist.end());
    }

    /// @brief Constructs an element in-place before `pos`, forwarding `args` to T's constructor.
    /// @details Time:  O(n) — shifts elements after pos to make room
    ///          Space: O(1) — no allocation is performed
    ///          Invalidates iterators and references from pos onward.
    /// @param pos Iterator before which the element is constructed. May be end().
    /// @param args Arguments to forward to the constructor of T.
    /// @return Iterator to the emplaced element.
    /// @exception std::length_error If size() == N.
    template <typename... Args>
    iterator emplace(const_iterator pos, Args&&... args);

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count
    ///          Space: O(1)
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional default-inserted elements are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @exception std::length_error if count > N
    /// @param count new size of the container
    void resize(size_type count)
    {
        resizeImpl(count);
    }

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count
    ///          Space: O(1)
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional default-inserted elements are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @exception std::length_error if count > N
    /// @param count new size of the container
    /// @param value the value to initialize the new elements with
    void resize(size_type count, const_reference value)
    {
        resizeImpl(count, value);
    }

    /// @brief Swaps the contents of this container with `other` element-by-element.
    ///        Iterators remain valid but now refer to the other container's elements.
    /// @details Time:  O(n) — swaps elements one-by-one since each object owns its own stack buffer
    ///          Space: O(1)
    ///          noexcept when T is nothrow move constructible and assignable, since swapping is implemented with
    ///          the container's move operations.
    /// @param other Container to swap with.
    void swap(FixedArrayList& other) noexcept(std::is_nothrow_move_assignable<T>::value &&
                                              std::is_nothrow_move_constructible<T>::value);

    /// @brief Destroys all elements. size() becomes zero; capacity() is unchanged.
    /// @details Time:  O(n) — destructs each element
    ///          Space: O(1)
    ///          Invalidates all iterators and references to elements.
    void clear();

  private:
    /// @brief Current number of live elements in the container.
    size_type m_size;

    /// @brief Fixed sized storage for this container
    alignas(T) unsigned char m_data[sizeof(T) * (N == 0 ? 1 : N)];

    /// @brief Constructs a T at `location` from `args`.
    /// @param location Raw storage to construct into.
    /// @param args     Arguments forwarded to T's constructor. Pass nothing for T's default constructor
    template <typename... Args>
    void construct(T* location, Args&&... args)
    {
        stdx::Allocator<T> alloc; // use default allocator
        std::allocator_traits<stdx::Allocator<T>>::construct(alloc, location, std::forward<Args>(args)...);
    }

    /// @brief Destroys the T at `location`.
    /// @param location Pointer to the live object to destroy.
    void destroy(T* location)
    {
        stdx::Allocator<T> alloc; // use default allocator
        std::allocator_traits<stdx::Allocator<T>>::destroy(alloc, location);
    }

    /// @brief Resizes the container to contain count elements.
    /// @details Time:  O(n), where n is the difference between the current size and count
    ///          Space: O(1)
    ///          If the current size is equal to count, this function does nothing.
    ///          If the current size is greater than count, the container is reduced to its first count elements.
    ///          If the current size is less than count, then additional default-inserted elements are appended.
    ///          Invalidates all iterators and references if reallocation occurs; if count < size(), invalidates
    ///          iterators from count onward.
    /// @exception std::length_error if count > N
    /// @param count new size of the container
    /// @param value the value to initialize the new elements with; leave blank for default initialization;
    template <typename... Args>
    void resizeImpl(size_type count, Args&&... args);
};

/// region - FixedArrayList Inline Implementation ///

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
inline FixedArrayList<T, N>::FixedArrayList()
    : ContiguousContainer<FixedArrayList, T>()
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
inline FixedArrayList<T, N>::FixedArrayList(const FixedArrayList& other)
    : ContiguousContainer<FixedArrayList, T>(other)
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
    // Copy construct the elements in other
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    for (; m_size < other.m_size; ++m_size)
    {
        construct(data() + m_size, other[m_size]);
    }
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
inline FixedArrayList<T, N>::FixedArrayList(FixedArrayList&& other) noexcept(
    std::is_nothrow_move_constructible<T>::value)
    : ContiguousContainer<FixedArrayList, T>(std::move(other))
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
    // Move construct (steal) the elements in other
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    for (; m_size < other.m_size; ++m_size)
    {
        construct(data() + m_size, std::move(other[m_size]));
        destroy(other.data() + m_size); // destroy other's moved from element
    }

    other.m_size = 0;
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
FixedArrayList<T, N>::FixedArrayList(std::size_t count)
    : ContiguousContainer<FixedArrayList, T>()
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
    // Ensure size does not exceed FixedArrayList's capacity
    if (count > N)
    {
        throw std::length_error("Attempted to construct a FixedArrayList count objects > N");
    }

    // Fill the buffer with T objects
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    for (; m_size < count; ++m_size)
    {
        construct(data() + m_size);
    }
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
FixedArrayList<T, N>::FixedArrayList(std::size_t count, const T& value)
    : ContiguousContainer<FixedArrayList, T>()
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
    // Ensure size does not exceed FixedArrayList's capacity
    if (count > N)
    {
        throw std::length_error("Attempted to construct a FixedArrayList count objects > N");
    }

    // Fill the buffer with copies of value
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    for (; m_size < count; ++m_size)
    {
        construct(data() + m_size, value);
    }
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
template <typename InputIterator, typename>
inline FixedArrayList<T, N>::FixedArrayList(InputIterator first, InputIterator last)
    : ContiguousContainer<FixedArrayList, T>()
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{

    const std::size_t SIZE = std::distance(first, last);

    // Ensure size does not exceed FixedArrayList's capacity
    if (SIZE > N)
    {
        throw std::length_error("Attempted to construct a FixedArrayList with first and last iterators pointing to a "
                                "range larger than N");
    }

    // Copy construct the all elements in other
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    for (; m_size < SIZE; ++m_size, ++first)
    {
        construct(data() + m_size, *first);
    }
}

template <typename T, std::size_t N> // NOLINT(cppcoreguidelines-pro-type-member-init)
inline FixedArrayList<T, N>::FixedArrayList(std::initializer_list<T> init)
    : ContiguousContainer<FixedArrayList, T>()
    , m_size(0)
//  , m_data{} elements are placement-new'd into m_data on demand, zero-initializing is overhead
{
    // Ensure size does not exceed FixedArrayList's capacity
    if (init.size() > N)
    {
        throw std::length_error("Attempted to construct a FixedArrayList with initializer_list size() > N");
    }

    // Copy construct the all elements in other
    // Incrementing m_size as we construct is important. If T's constructor throws, ArrayList destructor will clean up
    // constructed objects.
    typename std::initializer_list<T>::iterator initIter = init.begin();
    for (; m_size < init.size(); ++m_size, ++initIter)
    {
        construct(data() + m_size, *initIter);
    }
}

template <typename T, std::size_t N>
inline FixedArrayList<T, N>::~FixedArrayList()
{
    clear();
}

template <typename T, std::size_t N>
inline FixedArrayList<T, N>& FixedArrayList<T, N>::operator=(const FixedArrayList& other)
{
    if (this == &other)
    {
        return *this;
    }

    // Assign elements from other
    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    icc::assignCopyFromRange(alloc, *this, other.begin(), other.m_size);

    m_size = other.m_size;
    return *this;
}

template <typename T, std::size_t N>
inline FixedArrayList<T, N>& FixedArrayList<T, N>::operator=(FixedArrayList&& other) noexcept(
    std::is_nothrow_move_assignable<T>::value && std::is_nothrow_move_constructible<T>::value)
{
    if (this == &other)
    {
        return *this;
    }

    // Assign elements from other. Other keeps its (now empty) buffer
    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    icc::assignMove(alloc, *this, alloc, other);

    m_size = other.m_size;
    other.m_size = 0;
    return *this;
}

template <typename T, std::size_t N>
template <typename... Args>
inline void FixedArrayList<T, N>::emplaceBack(Args&&... args)
{
    if (m_size == N)
    {
        throw std::length_error("Attempted to append to a full FixedArrayList");
    }
    stdx::Allocator<T> alloc; // stateless allocator
    std::allocator_traits<stdx::Allocator<T>>::construct(alloc, data() + m_size, std::forward<Args>(args)...);
    ++m_size;
}

template <typename T, std::size_t N>
inline void FixedArrayList<T, N>::popBack()
{
    stdx::Allocator<T> alloc; // stateless allocator
    std::allocator_traits<stdx::Allocator<T>>::destroy(alloc, data() + --m_size);
}

template <typename T, std::size_t N>
inline typename FixedArrayList<T, N>::iterator FixedArrayList<T, N>::insert(const_iterator pos, std::size_t count,
                                                                            const T& value)
{
    const size_type INDEX = static_cast<size_type>(pos - data());
    if (count == 0)
    {
        return data() + INDEX;
    }
    if (m_size + count > N)
    {
        throw std::length_error("Attempted to insert into a FixedArrayList beyond its capacity");
    }

    // Copy value before shifting in case it aliases an element the shift is about to move.
    const T VALUE_COPY(value);

    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    T* insertedElement = icc::insertFill(alloc, *this, INDEX, count, VALUE_COPY);
    m_size += count;
    return insertedElement;
}

template <typename T, std::size_t N>
template <class InputIt, typename>
inline typename FixedArrayList<T, N>::iterator FixedArrayList<T, N>::insert(const_iterator pos, InputIt first,
                                                                            InputIt last)
{
    const size_type INDEX = static_cast<size_type>(pos - data());
    const size_type COUNT = static_cast<size_type>(std::distance(first, last));
    if (COUNT == 0)
    {
        return data() + INDEX;
    }
    if (m_size + COUNT > N)
    {
        throw std::length_error("Attempted to insert into a FixedArrayList beyond its capacity");
    }

    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    T* insertedElement = icc::insertRange(alloc, *this, INDEX, COUNT, first);
    m_size += COUNT;
    return insertedElement;
}

template <typename T, std::size_t N>
template <typename... Args>
inline typename FixedArrayList<T, N>::iterator FixedArrayList<T, N>::emplace(const_iterator pos, Args&&... args)
{
    if (m_size == N)
    {
        throw std::length_error("Attempted to insert into a full FixedArrayList");
    }

    // Stateless allocator: allocator_traits routes construct through placement new, identical to construct().
    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    T* emplacedElement =
        icc::emplaceAt(alloc, *this, static_cast<size_type>(pos - data()), std::forward<Args>(args)...);
    ++m_size;
    return emplacedElement;
}

template <typename T, std::size_t N>
template <typename... Args>
inline void FixedArrayList<T, N>::resizeImpl(size_type count, Args&&... args)
{
    if (count > N)
    {
        throw std::length_error("Attempted to resize beyond the capacity of FixedArrayList");
    }

    stdx::Allocator<T> alloc;
    namespace icc = internal::contiguous_container;
    icc::resize(alloc, *this, count, std::forward<Args>(args)...);
    m_size = count;
}

template <typename T, std::size_t N>
inline void FixedArrayList<T, N>::swap(FixedArrayList& other) noexcept(std::is_nothrow_move_assignable<T>::value &&
                                                                       std::is_nothrow_move_constructible<T>::value)
{
    // Move (not copy) through a temporary so swap works for move-only T and avoids a full copy
    FixedArrayList temp(std::move(*this));

    *this = std::move(other);
    other = std::move(temp);
}

template <typename T, std::size_t N>
inline void FixedArrayList<T, N>::clear()
{
    while (m_size > 0)
    {
        popBack();
    }
}
/// endregion - FixedArrayList Inline Implementation ///

} // namespace stdx

#endif

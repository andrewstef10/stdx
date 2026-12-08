#ifndef INTERNAL_CONTIGUOUS_CONTAINER_H
#define INTERNAL_CONTIGUOUS_CONTAINER_H

#include <cstddef>
#include <stdexcept>
#include <stdx/memory.h>
#include <utility>

namespace stdx { namespace internal { namespace contiguous_container {

/// @brief Returns a reference to the element at specified location `index`, with bounds checking.
/// @details If index is not within the range of the container, an exception of type std::out_of_range is thrown.
///          Time:  O(1)
///          Space: O(1)
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @param container The contiguous container storing elements to index
/// @param index Position of the element to return.
/// @return Reference to the requested element.
/// @exception std::out_of_range if `index` is out of range (index >= size()).
template <typename Container>
auto at(Container& container, typename Container::size_type index) -> decltype(container[index])
{
    if (index >= container.size())
    {
        throw std::out_of_range("Index is outside the bounds of the container");
    }
    return container[index];
}

/// @brief Compares two contiguous containers element-by-element using operator==, stopping at the first mismatch.
/// @details Time:  O(n)
///          Space: O(1)
///          Requires Container::value_type to be equality-comparable (operator== defined).
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @param lhs lhs contiguous container to compare
/// @param rhs rhs contiguous container to compare
/// @return True if the elements of both containers compare equal.
template <typename Container>
bool equals(const Container& lhs, const Container& rhs)
{
    using size_type = typename Container::size_type; // typically std::size_t

    if (lhs.size() != rhs.size())
    {
        return false;
    }

    for (size_type i = 0; i < lhs.size(); ++i)
    {
        if (!(lhs[i] == rhs[i]))
        {
            return false;
        }
    }
    return true;
}

/// @brief Performs a lexicographic less-than comparison using operator<.
/// @details Time:  O(n)
///          Space: O(1)
///          Requires Container::value_type to be less-than-comparable (operator< defined).
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @param lhs Reference to the lhs contiguous container to compare
/// @param rhs Reference to the rhs contiguous container to compare
/// @return True if `lhs` is lexicographically less than `rhs`
template <typename Container>
bool lessThan(const Container& lhs, const Container& rhs)
{
    using size_type = typename Container::size_type; // typically std::size_t

    for (size_type i = 0; i < lhs.size() && i < rhs.size(); ++i)
    {
        if (lhs[i] < rhs[i])
        {
            return true;
        }
        if (rhs[i] < lhs[i])
        {
            return false;
        }
    }
    return lhs.size() < rhs.size();
}

/// @brief Closes the gap [first, last) by moving the elements [last, container.size()) down onto it.
/// @details Time:  O(n), where n = container.size() - last
///          Space: O(1)
///          Precondition: first <= last <= container.size().
///          The elements [last, container.size()) are move-assigned into [first, first + container.size() - last). The
///          tail behind the returned count is left holding live, moved-from objects that the caller remains responsible
///          for destroying. Does nothing if the range is empty.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @param container The contiguous container storing elements to shift
/// @param first Position of the first element of the gap to close.
/// @param last  Position one past the last element of the gap to close.
/// @return The container's new logical element count (the position where the moved-from tail begins).
template <typename Container, typename SizeType = typename Container::size_type>
std::size_t shiftLeft(Container& container, SizeType first, SizeType last)
{
    if (first == last)
    {
        return container.size();
    }

    SizeType left = first;
    for (SizeType right = last; right < container.size(); ++left, ++right)
    {
        container[left] = std::move(container[right]);
    }
    return left;
}

/// @brief Opens a gap of `width` slots at `index` by moving the elements [index, container.size()) up by `width`.
/// @details Time:  O(n), where n = container.size() - index
///          Space: O(1)
///          Precondition: index <= container.size(), and the container holds raw storage for at least
///          container.size() + width elements. A moved element that lands at or past the original size() is raw
///          storage, so it is move-constructed through the allocator; one that lands within the original size() is
///          live, so it is move-assigned. The opened gap itself, [index, index + width), is left untouched: the
///          caller is responsible for filling it and for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @param alloc  Allocator used to construct elements.
/// @param container The contiguous container storing elements to shift
/// @param index  Position of the gap to open.
/// @param width  Number of slots to open. Defaults to 1.
template <typename Allocator, typename Container, typename SizeType = typename Container::size_type>
void shiftRight(Allocator& alloc, Container& container, SizeType index, SizeType width = 1)
{
    const SizeType OLD_SIZE = container.size();

    // Walk sources from the end down to index so no source is overwritten before it is read.
    for (SizeType i = OLD_SIZE; i-- > index;)
    {
        SizeType newPosition = i + width;
        if (newPosition >= OLD_SIZE)
        {
            // Construct elements if newPosition is >= than the size of the container
            std::allocator_traits<Allocator>::construct(alloc, container.data() + newPosition, std::move(container[i]));
        }
        else
        {
            // Assign elements if newPosition is < the size of the container
            container[newPosition] = std::move(container[i]);
        }
    }
}

/// @brief Constructs an element at `index`, opening a one-slot gap in [index, container.size()) if needed.
/// @details Time:  O(n), where n = container.size() - index
///          Space: O(1)
///          Precondition: index <= container.size(), and the buffer holds raw storage for at least container.size() + 1
///          elements. For a middle insert the value is built into a temporary before shifting, so it remains correct
///          even when `args` alias an element already in the buffer. For index == container.size() the destination is
///          raw storage and the element is constructed directly in place. The caller remains responsible for tracking
///          the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @tparam T The value_type type trait of the container
/// @param alloc  Allocator used to construct appended elements.
/// @param container The contiguous container to emplace into.
/// @param index  Position at which the new element is constructed (0..container.size()).
/// @param args   Arguments forwarded to Container::value_type's constructor.
/// @return Pointer to the newly constructed element.
template <typename Allocator, typename Container, typename... Args, typename SizeType = typename Container::size_type,
          typename T = typename Container::value_type>
T* emplaceAt(Allocator& alloc, Container& container, SizeType index, Args&&... args)
{
    if (index < container.size())
    {
        // Middle: build the value first so it stays correct even when args alias an existing element,
        // open a one-slot gap, then move the value into the now-live slot.
        T value(std::forward<Args>(args)...);
        shiftRight(alloc, container, index);
        container[index] = std::move(value);
    }
    else
    {
        // End: the destination is raw storage, so construct the element directly in place.
        std::allocator_traits<Allocator>::construct(alloc, container.data() + index, std::forward<Args>(args)...);
    }
    return container.data() + index;
}

/// @brief Inserts `width` copies of `value` at `index`, opening the gap via shiftRight() and filling it in one call.
/// @details Time:  O(n + width), where n = container.size() - index
///          Space: O(1)
///          Precondition: index <= container.size(), and the container holds raw storage for at least
///          container.size() + width elements. A gap slot that lands below the pre-shift size() is a live (now
///          moved-from) element and is copy-assigned; one at or past it is raw storage and is copy-constructed
///          through the allocator. The caller remains responsible for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @tparam T The value_type type trait of the container
/// @param alloc     Allocator used to construct elements landing in raw storage.
/// @param container The contiguous container to insert into.
/// @param index     Position at which the copies are inserted (0..container.size()).
/// @param width     Number of copies of `value` to insert.
/// @param value     Value to copy into every inserted slot.
/// @return Pointer to the first inserted element.
template <typename Allocator, typename Container, typename SizeType = typename Container::size_type,
          typename T = typename Container::value_type>
T* insertFill(Allocator& alloc, Container& container, SizeType index, SizeType width, const T& value)
{
    const SizeType OLD_SIZE = container.size();
    shiftRight(alloc, container, index, width);

    const SizeType ASSIGN_COUNT = width < (OLD_SIZE - index) ? width : (OLD_SIZE - index);
    SizeType i = 0;
    for (; i < ASSIGN_COUNT; ++i)
    {
        container[index + i] = value;
    }
    for (; i < width; ++i)
    {
        std::allocator_traits<Allocator>::construct(alloc, container.data() + index + i, value);
    }
    return container.data() + index;
}

/// @brief Inserts `width` elements copied from `first` at `index`.
/// @details Time:  O(n + width), where n = container.size() - index
///          Space: O(1)
///          Precondition: index <= container.size(), and the container holds raw storage for at least
///          container.size() + width elements. `first` yields at least `width` elements and does not alias the
///          container. A gap slot that lands below the pre-shift size() is a live (now moved-from) element and is
///          copy-assigned; one at or past it is raw storage and is copy-constructed through the allocator. The
///          caller remains responsible for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam ForwardIt A forward iterator.
/// @tparam SizeType The size_type type trait of the container
/// @tparam T The value_type type trait of the container
/// @param alloc     Allocator used to construct elements landing in raw storage.
/// @param container The contiguous container to insert into.
/// @param index     Position at which the elements are inserted (0..container.size()).
/// @param width     Number of elements to insert.
/// @param first     Forward iterator to the first of `width` elements to copy in.
/// @return Pointer to the first inserted element.
template <typename Allocator, typename Container, typename ForwardIt, typename SizeType = typename Container::size_type,
          typename T = typename Container::value_type>
T* insertRange(Allocator& alloc, Container& container, SizeType index, SizeType width, ForwardIt first)
{
    const SizeType OLD_SIZE = container.size();
    shiftRight(alloc, container, index, width);

    const SizeType ASSIGN_COUNT = width < (OLD_SIZE - index) ? width : (OLD_SIZE - index);
    SizeType i = 0;
    for (; i < ASSIGN_COUNT; ++i, ++first)
    {
        container[index + i] = *first;
    }
    for (; i < width; ++i, ++first)
    {
        std::allocator_traits<Allocator>::construct(alloc, container.data() + index + i, *first);
    }
    return container.data() + index;
}

/// @brief Resizes the container to contain count elements.
/// @details Time:  O(n), where n is the difference between container.size() and count
///          Space: O(1)
///          Precondition: the buffer holds raw storage for at least count elements.
///          If container.size() is equal to count, this function does nothing.
///          If container.size() is greater than count, the buffer is reduced to its first count elements.
///          If container.size() is less than count, additional elements constructed from `args` are appended.
///          The caller remains responsible for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @param alloc  Allocator used to construct appended elements or destroy surplus elements.
/// @param container The contiguous container storing elements to resize
/// @param count  Number of desired elements in the buffer.
/// @param args   Arguments forwarded to Container::value_type's constructor if additional Container::value_type
///               constructions are needed.
template <typename Allocator, typename Container, typename... Args, typename SizeType = typename Container::size_type>
void resize(Allocator& alloc, Container& container, SizeType count, Args&&... args)
{
    if (container.size() < count)
    {
        for (SizeType i = container.size(); i < count; ++i)
        {
            std::allocator_traits<Allocator>::construct(alloc, container.data() + i, std::forward<Args>(args)...);
        }
    }
    else
    {
        for (SizeType i = container.size(); i > count; --i)
        {
            std::allocator_traits<Allocator>::destroy(alloc, container.data() + (i - 1));
        }
    }
}

/// @brief Replaces the live elements of `dest` with `count` copies of `value`.
/// @details Time:  O(n), where n = max(dest.size, count)
///          Space: O(1)
///          Precondition: dest holds dest.size live elements backed by raw storage for at least count elements, and
///          `value` is not an element of dest.
///          The caller remains responsible for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @tparam T The value_type type trait of the container
/// @param alloc Allocator used to construct appended elements or destroy surplus elements.
/// @param dest  The contiguous container to emplace into assign.
/// @param count Number of copies of `value` the container holds afterwards.
/// @param value Value to fill the container with.
template <typename Allocator, typename Container, typename SizeType = Container::size_type,
          typename T = Container::value_type>
void assignCopyFromValue(Allocator& alloc, Container& dest, SizeType count, const T& value)
{
    if (dest.size() < count)
    {
        // Copy assign over the live elements
        SizeType i = 0;
        for (; i < dest.size(); ++i)
        {
            dest[i] = value;
        }

        // Copy construct the remaining elements into raw storage
        for (; i < count; ++i)
        {
            std::allocator_traits<Allocator>::construct(alloc, dest.data() + i, value);
        }
    }
    else
    {
        // Copy assign over the first count live elements
        SizeType i = 0;
        for (; i < count; ++i)
        {
            dest[i] = value;
        }

        // Destroy the surplus elements
        for (; i < dest.size(); ++i)
        {
            std::allocator_traits<Allocator>::destroy(alloc, dest.data() + i);
        }
    }
}

/// @brief Replaces the live elements of `dest` with copies of the elements of the container defined by the forward
///        iterator `first` and `count` number of elements past `first`.
/// @details Time:  O(n), where n = max(dest.size, src.size)
///          Space: O(1)
///          Precondition: dest holds dest.size live elements backed by raw storage for at least src.size elements, and
///          does not overlap src. The caller remains responsible for tracking the new element count.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam ForwardIt A forward iterator.
/// @tparam SizeType The size_type type trait of the container
/// @param alloc Allocator used to construct appended elements or destroy surplus elements.
/// @param dest  Container of the live destination elements.
/// @param first Forward iterator pointing to the first element to copy assign to dest.
/// @param count Number of elements to copy starting with `first`
template <typename Allocator, typename Container, typename ForwardIt, typename SizeType = Container::size_type>
void assignCopyFromRange(Allocator& alloc, Container& dest, ForwardIt first, SizeType count)
{
    SizeType i = 0;
    ForwardIt src = first;
    if (dest.size() < count)
    { // if dest contains less elements than src
        // Copy assign all elements from src up to dest's live count
        for (; i < dest.size(); ++i, ++src)
        {
            dest[i] = *src;
        }

        // Copy construct the remaining elements from src
        for (; i < count; ++i, ++src)
        {
            std::allocator_traits<Allocator>::construct(alloc, dest.data() + i, *src);
        }
    }
    else
    {
        // Copy assign all elements from src
        for (; i < count; ++i, ++src)
        {
            dest[i] = *src;
        }

        // Destroy the surplus elements in dest
        for (; i < dest.size(); ++i)
        {
            std::allocator_traits<Allocator>::destroy(alloc, dest.data() + i);
        }
    }
}

/// @brief Move-constructs the elements of `src` into the raw storage at `dest`, destroying each source element as it is
///        consumed.
/// @details Time:  O(n), where n = src.size
///          Space: O(1)
///          Precondition: dest is raw storage for at least src.size elements and does not overlap src.
///          After the call src holds no live elements. The caller remains responsible for tracking both
///          containers' element counts.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @tparam SizeType The size_type type trait of the container
/// @tparam T The value_type type trait of the container
/// @param destAlloc Allocator used to construct appended elements to `dest`.
/// @param dest      Pointer to the raw storage receiving the moved elements.
/// @param srcAlloc  Allocator used to destroy surplus elements from `src`.
/// @param src       Container of the elements to move from.
template <typename DestAllocator, typename SrcAllocator, typename Container, typename SizeType = Container::size_type,
          typename T = Container::value_type>
void constructMove(DestAllocator& destAlloc, T* dest, SrcAllocator& srcAlloc, Container& src)
{
    for (SizeType i = 0; i < src.size(); ++i)
    {
        std::allocator_traits<DestAllocator>::construct(destAlloc, dest + i, std::move(src[i]));
        std::allocator_traits<SrcAllocator>::destroy(srcAlloc, src.data() + i); // Destroy src's moved-from elements
    }
}

/// @brief Replaces the live elements of `dest` by moving the elements of `src` into them, destroying each
///        source element as it is consumed.
/// @details Time:  O(n), where n = max(dest.size, src.size)
///          Space: O(1)
///          Precondition: dest holds dest.size live elements backed by raw storage for at least src.size elements, and
///          does not overlap src. After the call src holds no live elements. The caller remains responsible for
///          tracking both containers' element counts.
/// @tparam Allocator std::allocator class or similar.
/// @tparam Container Contiguous container with public data(), size() and operator[] functions, as well as size_type and
///         value_type type traits.
/// @param destAlloc Allocator used to construct appended elements to `dest`.
/// @param dest      Container of the live destination elements.
/// @param srcAlloc  Allocator used to destroy surplus elements from `src`.
/// @param src       Container of the elements to move from.
template <typename DestAllocator, typename SrcAllocator, typename Container>
void assignMove(DestAllocator& destAlloc, Container& dest, SrcAllocator& srcAlloc, Container& src)
{
    using SizeType = typename Container::size_type;

    if (dest.size() < src.size()) // if dest contains less elements than src
    {
        // Move assign all elements from src up to dest's live count
        SizeType i = 0;
        for (; i < dest.size(); ++i)
        {
            dest[i] = std::move(src[i]);
            std::allocator_traits<SrcAllocator>::destroy(srcAlloc, src.data() + i); // Destroy src's moved-from elements
        }

        // Move construct the remaining elements from src
        for (; i < src.size(); ++i)
        {
            std::allocator_traits<DestAllocator>::construct(destAlloc, dest.data() + i, std::move(src[i]));
            std::allocator_traits<SrcAllocator>::destroy(srcAlloc, src.data() + i); // Destroy src's moved-from elements
        }
    }
    else
    {
        // Move assign all elements from src
        SizeType i = 0;
        for (; i < src.size(); ++i)
        {
            dest[i] = std::move(src[i]);
            std::allocator_traits<SrcAllocator>::destroy(srcAlloc, src.data() + i); // Destroy src's moved-from elements
        }

        // Destroy the surplus elements in dest
        for (; i < dest.size(); ++i)
        {
            std::allocator_traits<DestAllocator>::destroy(destAlloc, dest.data() + i);
        }
    }
}
}}} // namespace stdx::internal::contiguous_container

#endif

#ifndef NW4R_UT_LINK_LIST_H
#define NW4R_UT_LINK_LIST_H
/******************************************************************************
 *
 * LinkList.h: intrusive doubly-linked list (elements embed a LinkListNode).
 * This NW4R release names its ut headers without the module prefix (retail
 * game-code asserts cite "LinkList.h", lines 403 and 573).
 ******************************************************************************/
#include <nw4r/types_nw4r.h>

#include <nw4r/db/db_assert.h>
#include <nw4r/ut/ut_NonCopyable.h>

namespace nw4r {
namespace ut {

// Forward declarations
namespace detail {
class LinkListImpl;
} // namespace detail

/******************************************************************************
 *
 * LinkListNode
 *
 ******************************************************************************/
/**
 * Link node embedded in every list element.
 *
 * A node that is not in a list has NULL links.
 */
class LinkListNode : private NonCopyable {
    friend class detail::LinkListImpl;

public:
    LinkListNode() { Init(); }

    void Init() {
        mNext = NULL;
        mPrev = NULL;
    }

    /**
     * Gets the next node in the list.
     *
     * @return Next node (the list's sentinel node after the last element)
     */
    LinkListNode* GetNext() const {
        return mNext;
    }

    /**
     * Gets the previous node in the list.
     *
     * @return Previous node (the list's sentinel node before the first element)
     */
    LinkListNode* GetPrev() const {
        return mPrev;
    }

private:
    LinkListNode* mNext; // at 0x0
    LinkListNode* mPrev; // at 0x4
};

namespace detail {

/******************************************************************************
 *
 * LinkListImpl
 *
 ******************************************************************************/
/**
 * Untyped list implementation shared by every LinkList specialization.
 *
 * The list keeps a sentinel node: the first element follows it and the last
 * element precedes it, so an empty list links the sentinel to itself.
 */
class LinkListImpl : private NonCopyable {
public:
    // Forward declarations
    class ConstIterator;

    /**************************************************************************
     *
     * Iterator
     *
     **************************************************************************/
    class Iterator {
        friend class LinkListImpl;
        friend class ConstIterator;

    public:
        Iterator() : mNode(NULL) {}

        /**
         * Constructs an iterator that refers to the specified node.
         *
         * @param pNode Node
         */
        explicit Iterator(LinkListNode* pNode) : mNode(pNode) {}

        Iterator& operator++() {
            mNode = mNode->GetNext();
            return *this;
        }

        Iterator& operator--() {
            mNode = mNode->GetPrev();
            return *this;
        }

        LinkListNode* operator->() const {
            return mNode;
        }

        friend bool operator==(LinkListImpl::Iterator lhs,
                               LinkListImpl::Iterator rhs) {
            return lhs.mNode == rhs.mNode;
        }

    private:
        LinkListNode* mNode; // at 0x0
    };

    /**************************************************************************
     *
     * ConstIterator
     *
     **************************************************************************/
    class ConstIterator {
        friend class LinkListImpl;

    public:
        /**
         * Constructs a const iterator from a mutable one.
         *
         * @param it Iterator
         */
        explicit ConstIterator(Iterator it) : mNode(it.mNode) {}

        ConstIterator& operator++() {
            mNode = mNode->GetNext();
            return *this;
        }

        ConstIterator& operator--() {
            mNode = mNode->GetPrev();
            return *this;
        }

        const LinkListNode* operator->() const {
            return mNode;
        }

        friend bool operator==(LinkListImpl::ConstIterator lhs,
                               LinkListImpl::ConstIterator rhs) {
            return lhs.mNode == rhs.mNode;
        }

    private:
        LinkListNode* mNode; // at 0x0
    };

    /**
     * Gets an iterator that refers to the specified node.
     *
     * @param pNode Node
     */
    static Iterator GetIteratorFromPointer(LinkListNode* pNode) {
        return Iterator(pNode);
    }

    LinkListImpl() {
        Initialize_();
    }

    ~LinkListImpl();

    Iterator GetBeginIter() {
        return Iterator(mNode.GetNext());
    }

    Iterator GetEndIter() {
        return Iterator(&mNode);
    }

    /**
     * Links a node in front of the specified position.
     *
     * @param it Position
     * @param pNode Node to link
     * @return Iterator to the inserted node
     */
    Iterator Insert(Iterator it, LinkListNode* pNode);

    /**
     * Unlinks the node at the specified position.
     *
     * @param it Position
     * @return Iterator to the following node
     */
    Iterator Erase(Iterator it);

    /**
     * Unlinks the specified node.
     *
     * @param pNode Node
     * @return Iterator to the following node
     */
    Iterator Erase(LinkListNode* pNode);

    /**
     * Unlinks every node in [begin, end).
     *
     * Retail keeps the range-erase inline (no standalone symbol in the
     * ut_LinkList split slice); callers inline it.
     *
     * @param begin First node
     * @param end Node past the last one
     * @return end
     */
    Iterator Erase(Iterator begin, Iterator end) {
        LinkListNode* pIt = begin.mNode;
        LinkListNode* pEnd = end.mNode;

        while (pIt != pEnd) {
            LinkListNode* pNext = pIt->mNext;
            Erase(pIt);
            pIt = pNext;
        }

        return Iterator(pEnd);
    }

    u32 GetSize() const {
        return mSize;
    }

    bool IsEmpty() const {
        return mSize == 0;
    }

    void PopFront() {
        Erase(GetBeginIter());
    }

    void PopBack() {
        Erase(--GetEndIter());
    }

    void Clear();

private:
    void Initialize_() {
        mSize = 0;
        mNode.mNext = &mNode;
        mNode.mPrev = &mNode;
    }

private:
    u32 mSize;          // at 0x0
    LinkListNode mNode; // at 0x4
};

/******************************************************************************
 *
 * ReverseIterator
 *
 ******************************************************************************/
/**
 * Adapts a bidirectional list iterator to walk the list backwards.
 *
 * @tparam TIter Base iterator type (exposes the element type as TElem)
 */
template <typename TIter> class ReverseIterator {
public:
    /**
     * Constructs a reverse iterator from its base position.
     *
     * @param it Base iterator (one past the element this refers to)
     */
    explicit ReverseIterator(TIter it) : mCurrent(it) {}

    TIter GetBase() const {
        return mCurrent;
    }

    ReverseIterator& operator++() {
        --mCurrent;
        return *this;
    }

    const typename TIter::TElem* operator->() const {
        return &this->operator*();
    }

    typename TIter::TElem& operator*() const {
        TIter it = mCurrent;
        return *--it;
    }

    friend bool operator==(const ReverseIterator& rLhs,
                           const ReverseIterator& rRhs) {
        return rLhs.mCurrent == rRhs.mCurrent;
    }

    friend bool operator!=(const ReverseIterator& rLhs,
                           const ReverseIterator& rRhs) {
        return !(rLhs.mCurrent == rRhs.mCurrent);
    }

private:
    TIter mCurrent; // at 0x0
};

} // namespace detail

/******************************************************************************
 *
 * LinkList
 *
 ******************************************************************************/
/**
 * Typed intrusive list.
 *
 * @tparam T Element type
 * @tparam Ofs Offset of the element's LinkListNode member
 */
template <typename T, int Ofs> class LinkList : public detail::LinkListImpl {
public:
    // Forward declarations
    class ConstIterator;

    /**************************************************************************
     *
     * Iterator
     *
     **************************************************************************/
    /**
     * Element iterator.
     */
    class Iterator {
        friend class LinkList;
        friend class ConstIterator;

    public:
        // Element type must be visible to ReverseIterator
        typedef T TElem;

    public:
        /**
         * Constructs an iterator that refers to no element.
         */
        Iterator() : mIterator(NULL) {}

        /**
         * Constructs an iterator from a node iterator.
         *
         * @param it Node iterator
         */
        explicit Iterator(LinkListImpl::Iterator it) : mIterator(it) {}

        /**
         * Advances to the next element.
         */
        Iterator& operator++() {
            ++mIterator;
            return *this;
        }

        /**
         * Moves back to the previous element.
         */
        Iterator& operator--() {
            --mIterator;
            return *this;
        }

        /**
         * Advances to the next element (postfix).
         *
         * @return Iterator to the element before the move
         */
        Iterator operator++(int) {
            Iterator ret = *this;
            ++*this;
            return ret;
        }

        /**
         * Gets the current element.
         */
        T* operator->() const {
            T* p = GetPointerFromNode(mIterator.operator->()); return p;
        }

        /**
         * Gets the current element.
         */
        T& operator*() const {
            T* p = this->operator->();
            NW4R_ASSERT_PTR(p);
            return *p;
        }

        friend bool operator==(Iterator lhs, Iterator rhs) {
            return lhs.mIterator == rhs.mIterator;
        }

        friend bool operator!=(Iterator lhs, Iterator rhs) {
            return !(lhs == rhs);
        }

    private:
        LinkListImpl::Iterator mIterator; // at 0x0
    };

    /**************************************************************************
     *
     * ConstIterator
     *
     **************************************************************************/
    // Element iterator (const view); same interface as Iterator.
    class ConstIterator {
        friend class LinkList;

    public:
        // Element type must be visible to ReverseIterator
        typedef T TElem;

    public:
        explicit ConstIterator(LinkListImpl::Iterator it) : mIterator(it) {}

        explicit ConstIterator(Iterator it) : mIterator(it.mIterator) {}

        ConstIterator& operator++() {
            ++mIterator;
            return *this;
        }

        ConstIterator& operator--() {
            --mIterator;
            return *this;
        }

        ConstIterator operator++(int) {
            ConstIterator ret = *this;
            ++*this;
            return ret;
        }

        const T* operator->() const {
            return GetPointerFromNode(mIterator.operator->());
        }

        const T& operator*() const {
            return *this->operator->();
        }

        friend bool operator==(ConstIterator lhs, ConstIterator rhs) {
            return lhs.mIterator == rhs.mIterator;
        }

        friend bool operator!=(ConstIterator lhs, ConstIterator rhs) {
            return !(lhs == rhs);
        }

    private:
        LinkListImpl::ConstIterator mIterator; // at 0x0
    };

public:
    // Shorthand names for reverse iterator types
    typedef detail::ReverseIterator<Iterator> RevIterator;
    typedef detail::ReverseIterator<ConstIterator> ConstRevIterator;

public:
    LinkList() {}

    /**
     * Gets an iterator to the first element.
     */
    Iterator GetBeginIter() {
        return Iterator(LinkListImpl::GetBeginIter());
    }
    ConstIterator GetBeginIter() const {
        return ConstIterator(const_cast<LinkList*>(this)->GetBeginIter());
    }
    RevIterator GetBeginReverseIter() {
        return RevIterator(GetBeginIter());
    }
    ConstRevIterator GetBeginReverseIter() const {
        return ConstRevIterator(GetBeginIter());
    }

    /**
     * Gets an iterator past the last element.
     */
    Iterator GetEndIter() {
        return Iterator(LinkListImpl::GetEndIter());
    }
    ConstIterator GetEndIter() const {
        return ConstIterator(const_cast<LinkList*>(this)->GetEndIter());
    }
    RevIterator GetEndReverseIter() {
        return RevIterator(GetEndIter());
    }
    ConstRevIterator GetEndReverseIter() const {
        return ConstRevIterator(GetEndIter());
    }

    /**
     * Links an element in front of the specified position.
     */
    Iterator Insert(Iterator it, T* pElem) {
        return Iterator(
            LinkListImpl::Insert(it.mIterator, GetNodeFromPointer(pElem)));
    }

    /**
     * Unlinks the specified element.
     */
    Iterator Erase(T* pElem) {
        return Iterator(LinkListImpl::Erase(GetNodeFromPointer(pElem)));
    }

    Iterator Erase(Iterator it) {
        return Iterator(LinkListImpl::Erase(it.mIterator));
    }

    void PushBack(T* pElem) {
        Insert(GetEndIter(), pElem);
    }

    /**
     * Gets the first element.
     */
    T& GetFront() {
        return *GetBeginIter();
    }
    const T& GetFront() const {
        return *GetBeginIter();
    }

    /**
     * Gets the last element.
     */
    T& GetBack() {
        return *--GetEndIter();
    }
    const T& GetBack() const {
        return *--GetEndIter();
    }

    static Iterator GetIteratorFromPointer(T* pElem) {
        return GetIteratorFromPointer(GetNodeFromPointer(pElem));
    }

    static Iterator GetIteratorFromPointer(LinkListNode* pNode) {
        return Iterator(LinkListImpl::GetIteratorFromPointer(pNode));
    }

    static LinkListNode* GetNodeFromPointer(T* pElem) {
        return reinterpret_cast<LinkListNode*>(reinterpret_cast<char*>(pElem) +
                                               Ofs);
    }

    /**
     * Gets the element that embeds the specified link node.
     */
    static T* GetPointerFromNode(LinkListNode* p) {
        NW4R_ASSERT_PTR(p);
        return reinterpret_cast<T*>(reinterpret_cast<char*>(p) - Ofs);
    }

    static const T* GetPointerFromNode(const LinkListNode* pNode) {
        return reinterpret_cast<const T*>(reinterpret_cast<const char*>(pNode) -
                                          Ofs);
    }
};

} // namespace ut
} // namespace nw4r

/******************************************************************************
 *
 * Macros
 *
 ******************************************************************************/
/**
 * Declare typedef for linked-list specialization.
 */
#define NW4R_UT_LINKLIST_TYPEDEF_DECL(T)                                       \
    typedef nw4r::ut::LinkList<T, offsetof(T, node)> T##List;

/**
 * Declare typedef for linked-list specialization.
 *
 * Use the specified link node (name suffix) for classes with multiple nodes.
 */
#define NW4R_UT_LINKLIST_TYPEDEF_DECL_EX(T, SUFFIX)                            \
    typedef nw4r::ut::LinkList<T, offsetof(T, node##SUFFIX)> T##SUFFIX##List;

/**
 * Declare a member LinkListNode for use with the typedef.
 */
#define NW4R_UT_LINKLIST_NODE_DECL() nw4r::ut::LinkListNode node

/**
 * Declare a member LinkListNode for use with the typedef.
 *
 * Use the specified link node (name suffix) for classes with multiple nodes.
 */
#define NW4R_UT_LINKLIST_NODE_DECL_EX(SUFFIX)                                  \
    nw4r::ut::LinkListNode node##SUFFIX

/**
 * Explicitly instantiate a linked list specialization.
 * (RESERVED FOR MATCHING DECOMP HACKS)
 */
#if !defined(NONMATCHING)
#define NW4R_UT_LINKLIST_TYPEDEF_FORCE(T)                                      \
    template struct nw4r::ut::LinkList<T, offsetof(T, node)>
#else
#define NW4R_UT_LINKLIST_TYPEDEF_FORCE(T)
#endif

/**
 * Linked-list for-each macro.
 *
 * @param NAME Element name
 * @param LIST Reference to list
 * @param ... Statement(s) to execute
 */
#define NW4R_UT_LINKLIST_FOREACH(NAME, LIST, ...)                              \
    {                                                                          \
        typedef DECLTYPE((LIST).GetBeginIter()) IterType;                      \
                                                                               \
        for (IterType NAME = (LIST).GetBeginIter();                            \
             NAME != (LIST).GetEndIter(); ++NAME) {                            \
                                                                               \
            __VA_ARGS__;                                                       \
        }                                                                      \
    }

/**
 * List for-each macro, with robust iteration.
 *
 * @param NAME Element name
 * @param LIST Reference to list
 * @param ... Statement(s) to execute
 */
#define NW4R_UT_LINKLIST_FOREACH_SAFE(NAME, LIST, ...)                         \
    {                                                                          \
        typedef DECLTYPE((LIST).GetBeginIter()) IterType;                      \
                                                                               \
        for (IterType __impl__ = (LIST).GetBeginIter();                        \
             __impl__ != (LIST).GetEndIter();) {                               \
                                                                               \
            IterType NAME = __impl__++;                                        \
            __VA_ARGS__;                                                       \
        }                                                                      \
    }

#endif

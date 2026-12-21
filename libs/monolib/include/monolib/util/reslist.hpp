#pragma once

#include <types.h>
#include <new>
#include "monolib/util/MemManager.hpp"
#include "monolib/work/CWorkThreadSystem.hpp"
#include <algorithm>
#include <iterator>

// monolib resource list: a ring of nodes taken from a fixed node array
// (a node is free while its mNext is nullptr).
//
// Member shapes follow retail CScnFilterMan, which is built with inlining off
// and so emits every member it uses out of line, each right after its first
// caller: the item construct/destroy helpers take only the item, allocNode
// hands insert a free node, operator++(int) is copy + prefix ++, reserve and
// destroy forward to allocate and destroyList.

//size: 0xC
template <typename T>
struct _reslist_node {
    _reslist_node<T>* mNext; //0x0
    _reslist_node<T>* mPrev; //0x4
    T mItem; //0x8
};

// Construct / destroy the item held by a node. These are namespace-scope
// function templates: allocNode calls findFreeSlot first, yet retail
// CScnFilterMan emits the construct helper ahead of findFreeSlot. A class
// member would be emitted in call order (findFreeSlot first); a namespace-
// scope template is emitted in the retail order.
template <typename T>
inline void _reslist_construct(T* item, const T& value) {
    new (item) T(value);
}

template <typename T>
inline void _reslist_destroy(T* item) {
}

template <typename T>
class _reslist_base {
public:
    _reslist_base() {
        mList = nullptr;
        mCapacity = 0;
        unk1C = false;
        mStartNodePtr = &mStartNode;
        mStartNodePtr->mNext = &mStartNode;
        mStartNodePtr->mPrev = mStartNodePtr;
    }

    virtual ~_reslist_base() {
        clearList();

        if (unk1C == false) DELETE_ARRAY(mList);
    }

    // Mark a node free again.
    void freeNode(_reslist_node<T>* node) {
        node->mNext = nullptr;
    }

    void allocate(mtl::ALLOC_HANDLE handle, int capacity) {
        mList = new (handle) _reslist_node<T>[capacity];

        for (int i = 0; i < capacity; i++) {
            mList[i].mNext = nullptr;
        }

        mCapacity = capacity;
    }

    // First free node of the array. There is no handling for a full array:
    // the node one past the end is returned.
    _reslist_node<T>* findFreeSlot() {
        int i;
        for (i = 0; i < mCapacity; i++) {
            if (mList[i].mNext == nullptr) break;
        }
        return &mList[i];
    }

    _reslist_node<T>* allocNode(const T& value) {
        _reslist_node<T>* node = findFreeSlot();
        _reslist_construct(&node->mItem, value);
        return node;
    }

    void clearList() {
        _reslist_node<T>* node = mStartNodePtr->mNext;

        while (node != mStartNodePtr) {
            _reslist_node<T>* cur = node;
            node = node->mNext;
            _reslist_destroy(&cur->mItem);
            freeNode(cur);
        }

        mStartNodePtr->mNext = mStartNodePtr;
        mStartNodePtr->mPrev = mStartNodePtr;
    }

    void destroyList() {
        clearList();
        if (unk1C == false && mList != nullptr) {
            delete[] mList;
            mList = nullptr;
        }
        mCapacity = 0;
    }

    //0x0: vtable
    _reslist_node<T>* mStartNodePtr; //0x4
    _reslist_node<T> mStartNode; //0x8
    _reslist_node<T>* mList; //0x14
    int mCapacity; //0x18
    bool unk1C; //0x1C
};

template <typename T>
class reslist;

template <typename T>
class _reslist_const_iterator;

//Unofficial name
template <typename T, typename Ref, typename Ptr>
class _reslist_iterator {
    friend class reslist<T>;
    friend class _reslist_const_iterator<T>;
public:
    _reslist_iterator(){}
    explicit _reslist_iterator(_reslist_node<T>* node) : mNode(node){}
    _reslist_iterator(const _reslist_iterator& other) : mNode(other.mNode){}

    _reslist_iterator& operator++(){
        mNode = mNode->mNext;
        return *this;
    }

    _reslist_iterator operator++(int){
        _reslist_iterator temp = *this;
        ++*this;
        return temp;
    }

    _reslist_iterator& operator--(){
        mNode = mNode->mPrev;
        return *this;
    }

    _reslist_iterator operator--(int){
        _reslist_iterator temp = *this;
        --*this;
        return temp;
    }

    Ref operator*() const {
        return mNode->mItem;
    }

    Ptr operator->() const {
        return &operator*();
    }

    bool operator==(_reslist_iterator const& rhs) const {
        return mNode == rhs.mNode;
    }

    bool operator!=(_reslist_iterator const& rhs) const {
        return mNode != rhs.mNode;
    }

private:
    _reslist_node<T>* mNode; //0x0
};

//Unofficial name. Trivially copyable (returned in r3); what begin()/end()
//const hand out, e.g. to size()'s std::distance.
template <typename T>
class _reslist_const_iterator {
    friend class reslist<T>;
public:
    _reslist_const_iterator(){}
    explicit _reslist_const_iterator(_reslist_node<T>* node) : mNode(node){}
    _reslist_const_iterator(const _reslist_iterator<T, T&, T*>& other) : mNode(other.mNode){}

    _reslist_const_iterator& operator++(){
        mNode = mNode->mNext;
        return *this;
    }

    _reslist_const_iterator operator++(int){
        _reslist_const_iterator temp = *this;
        mNode = mNode->mNext;
        return temp;
    }

    const T& operator*() const {
        return mNode->mItem;
    }

    const T* operator->() const {
        return &operator*();
    }

    bool operator==(_reslist_const_iterator const& rhs) const {
        return mNode == rhs.mNode;
    }

    bool operator!=(_reslist_const_iterator const& rhs) const {
        return mNode != rhs.mNode;
    }

private:
    _reslist_node<T>* mNode; //0x0
};

//size: 0x20
template <typename T>
class reslist : public _reslist_base<T> {
public:
    typedef _reslist_iterator<T, T&, T*> iterator;
    typedef _reslist_const_iterator<T> const_iterator;

    reslist() : _reslist_base<T>() {
    }
    virtual ~reslist(){
    }

    iterator begin() {
        return iterator(this->mStartNodePtr->mNext);
    }
    iterator end() {
        return iterator(this->mStartNodePtr);
    }
    const_iterator begin() const {
        return const_iterator(this->mStartNodePtr->mNext);
    }
    const_iterator end() const {
        return const_iterator(this->mStartNodePtr);
    }

    T& front() {
        return *begin();
    }
    T& back() {
        return *--end();
    }

    const T& front() const {
        return *begin();
    }
    const T& back() const {
        return *--end();
    }

    // distance(begin(), end(), n): the iterator temps stay stack-resident in
    // deep inline contexts (CProc::pssCreateView); CScnFilterMan's
    // out-of-line expansion shows the (first, last, n) helper call.
    u32 size() const {
        u32 n = 0;
        std::distance(begin(), end(), n);
        return n;
    }

    bool empty() const {
        return this->mStartNodePtr->mNext == this->mStartNodePtr;
    }

    int capacity() const {
        return this->mCapacity;
    }

    void reserve(mtl::ALLOC_HANDLE handle, int capacity) {
        this->allocate(handle, capacity);
    }

    iterator find(const T& item){
        return std::find(begin(), end(), item);
    }

    void push_front(const T& item){
        insert(begin(), item);
    }

    iterator insert(iterator pos, const T& item){
        _reslist_node<T>* node = this->allocNode(item);
        node->mNext = pos.mNode;
        node->mPrev = pos.mNode->mPrev;
        pos.mNode->mPrev->mNext = node;
        pos.mNode->mPrev = node;
        return iterator(node);
    }

    void push_back(const T& item){
        insert(end(), item);
    }

    void remove(const T& item){
        _reslist_node<T>* curr;
        _reslist_node<T>* next;
        _reslist_node<T>* head;

        head = this->mStartNodePtr;
        curr = head->mNext;

        while(curr != head){ // walk; save next in case curr is unlinked
            next = curr->mNext;

            if(curr->mItem == item){ // unlink every entry holding item
                _reslist_node<T>* prev = curr->mPrev;
                prev->mNext = next;
                next->mPrev = prev;
                curr->mNext = nullptr;
            }

            curr = next;
        }
    }

    // remove() seeded from begin()/end(); used right after a find() so the walk reuses its nodes.
    void removeAll(const T& item){
        _reslist_node<T>* curr;
        _reslist_node<T>* next;
        _reslist_node<T>* head;
        curr = begin().mNode;
        head = end().mNode;
        while(curr != head){
            next = curr->mNext;
            if(curr->mItem == item){
                _reslist_node<T>* prev = curr->mPrev;
                prev->mNext = next;
                next->mPrev = prev;
                curr->mNext = nullptr;
            }
            curr = next;
        }
    }

    void pop_front(){
        _reslist_node<T>* prevNode;
        _reslist_node<T>* nextNode;
        _reslist_node<T>* frontNode;

        frontNode = this->mStartNodePtr->mNext;
        nextNode = frontNode->mNext;
        prevNode = frontNode->mPrev;
        prevNode->mNext = nextNode;
        nextNode->mPrev = prevNode;
        frontNode->mNext = nullptr;
    }

    iterator erase(iterator pos){
        _reslist_node<T>* node = pos.mNode;
        _reslist_node<T>* next;
        _reslist_node<T>* prev;

        prev = node->mPrev;
        next = node->mNext;
        prev->mNext = next;
        next->mPrev = prev;
        _reslist_destroy(&pos.mNode->mItem);
        this->freeNode(pos.mNode);
        return iterator(next);
    }

    void clear(){
        this->clearList();
    }

    void destroy(){
        this->destroyList();
    }
};

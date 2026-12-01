#pragma once
#include <cassert>

namespace mozilla {

template <typename T>
class LinkedList;

template <typename T>
class LinkedListElement {
 public:
  LinkedListElement() : mNext(this), mPrev(this), mIsSentinel(false) {}
  ~LinkedListElement() {
    if (!mIsSentinel && isInList()) remove();
  }
  bool isInList() const { return mNext != this; }
  void remove() {
    mPrev->mNext = mNext;
    mNext->mPrev = mPrev;
    mNext = this;
    mPrev = this;
  }
  T* getNext() { return mNext->mIsSentinel ? nullptr : static_cast<T*>(mNext); }
  const T* getNext() const {
    return mNext->mIsSentinel ? nullptr : static_cast<const T*>(mNext);
  }
  T* getPrevious() {
    return mPrev->mIsSentinel ? nullptr : static_cast<T*>(mPrev);
  }
  void setNext(T* aElem) {
    aElem->mNext = mNext;
    aElem->mPrev = this;
    mNext->mPrev = aElem;
    mNext = aElem;
  }
  void setPrevious(T* aElem) {
    aElem->mPrev = mPrev;
    aElem->mNext = this;
    mPrev->mNext = aElem;
    mPrev = aElem;
  }
 protected:
  explicit LinkedListElement(bool aIsSentinel)
      : mNext(this), mPrev(this), mIsSentinel(aIsSentinel) {}
  LinkedListElement* mNext;
  LinkedListElement* mPrev;
  bool mIsSentinel;
  friend class LinkedList<T>;
};

template <typename T>
class LinkedList {
 public:
  LinkedList() : mSentinel(true) {}
  bool isEmpty() const { return !mSentinel.isInList(); }
  void insertFront(T* aElem) { mSentinel.setNext(aElem); }
  void insertBack(T* aElem) { mSentinel.setPrevious(aElem); }
  T* getFirst() { return mSentinel.getNext(); }
  const T* getFirst() const { return mSentinel.getNext(); }
  T* getLast() { return mSentinel.getPrevious(); }
  T* popFirst() {
    T* f = getFirst();
    if (f) f->remove();
    return f;
  }
  T* popLast() {
    T* l = getLast();
    if (l) l->remove();
    return l;
  }
  void clear() {
    while (popFirst()) {}
  }
 private:
  LinkedListElement<T> mSentinel;
};

template <typename T>
class AutoCleanLinkedList : public LinkedList<T> {
 public:
  ~AutoCleanLinkedList() {
    while (T* elem = this->popFirst()) delete elem;
  }
};
}  // namespace mozilla

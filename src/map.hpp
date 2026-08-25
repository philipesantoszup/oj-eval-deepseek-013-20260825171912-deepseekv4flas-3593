/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct node {
      node *left, *right, *parent;
      int height;
      value_type *data;
      node() : left(nullptr), right(nullptr), parent(nullptr), height(1), data(nullptr) {}
   };

   Compare cmp;
   node *tail;
   size_t sz;

   node *new_node(const value_type &val) {
      node *n = new node;
      n->data = new value_type(val);
      return n;
   }

   void delete_node(node *n) {
      delete n->data;
      delete n;
   }

   int height_of(node *x) const { return x == nullptr ? 0 : x->height; }

   void update(node *x) {
      int hl = height_of(x->left), hr = height_of(x->right);
      x->height = (hl > hr ? hl : hr) + 1;
   }

   node *rotate_left(node *x) {
      node *y = x->right;
      x->right = y->left;
      if (y->left != nullptr) y->left->parent = x;
      y->left = x;
      y->parent = x->parent;
      x->parent = y;
      update(x);
      update(y);
      return y;
   }

   node *rotate_right(node *x) {
      node *y = x->left;
      x->left = y->right;
      if (y->right != nullptr) y->right->parent = x;
      y->right = x;
      y->parent = x->parent;
      x->parent = y;
      update(x);
      update(y);
      return y;
   }

   node *balance(node *x) {
      int bf = height_of(x->left) - height_of(x->right);
      if (bf > 1) {
         if (height_of(x->left->left) < height_of(x->left->right)) {
            x->left = rotate_left(x->left);
         }
         return rotate_right(x);
      }
      if (bf < -1) {
         if (height_of(x->right->right) < height_of(x->right->left)) {
            x->right = rotate_right(x->right);
         }
         return rotate_left(x);
      }
      return x;
   }

   node *insert_rec(node *cur, node *nn) {
      if (cur == nullptr) return nn;
      if (cmp(nn->data->first, cur->data->first)) {
         cur->left = insert_rec(cur->left, nn);
         cur->left->parent = cur;
      } else {
         cur->right = insert_rec(cur->right, nn);
         cur->right->parent = cur;
      }
      update(cur);
      return balance(cur);
   }

   node *erase_rec(node *cur, node *target) {
      if (cur == nullptr) return nullptr;
      if (cur == target) {
         if (target->left == nullptr) return target->right;
         if (target->right == nullptr) return target->left;
         node *succ = target->right;
         while (succ->left != nullptr) succ = succ->left;
         target->right = erase_rec(target->right, succ);
         if (target->right != nullptr) target->right->parent = target;
         succ->left = target->left;
         if (succ->left != nullptr) succ->left->parent = succ;
         succ->right = target->right;
         if (succ->right != nullptr) succ->right->parent = succ;
         update(succ);
         return balance(succ);
      }
      if (cmp(target->data->first, cur->data->first)) {
         cur->left = erase_rec(cur->left, target);
         if (cur->left != nullptr) cur->left->parent = cur;
      } else {
         cur->right = erase_rec(cur->right, target);
         if (cur->right != nullptr) cur->right->parent = cur;
      }
      update(cur);
      return balance(cur);
   }

   node *clone_rec(node *src) {
      if (src == nullptr) return nullptr;
      node *n = new_node(*(src->data));
      n->left = clone_rec(src->left);
      if (n->left != nullptr) n->left->parent = n;
      n->right = clone_rec(src->right);
      if (n->right != nullptr) n->right->parent = n;
      update(n);
      return n;
   }

   void destroy_rec(node *cur) {
      if (cur == nullptr) return;
      destroy_rec(cur->left);
      destroy_rec(cur->right);
      delete_node(cur);
   }

   node *find_node(const Key &key) const {
      node *cur = tail->left;
      while (cur != nullptr) {
         if (cmp(key, cur->data->first)) cur = cur->left;
         else if (cmp(cur->data->first, key)) cur = cur->right;
         else return cur;
      }
      return nullptr;
   }

  public:
   class const_iterator;
   class iterator {
      friend class const_iterator;
      friend class map;
      private:
       const map *mp;
       node *ptr;
       iterator(const map *m, node *p) : mp(m), ptr(p) {}
      public:
       iterator() : mp(nullptr), ptr(nullptr) {}

       iterator(const iterator &other) : mp(other.mp), ptr(other.ptr) {}

       iterator &operator=(const iterator &other) {
          if (this == &other) return *this;
          mp = other.mp;
          ptr = other.ptr;
          return *this;
       }

       iterator operator++(int) {
          iterator tmp(*this);
          ++(*this);
          return tmp;
       }

       iterator &operator++() {
          if (ptr == mp->tail) throw invalid_iterator();
          if (ptr->right != nullptr) {
             ptr = ptr->right;
             while (ptr->left != nullptr) ptr = ptr->left;
          } else {
             while (ptr->parent != mp->tail && ptr == ptr->parent->right) {
                ptr = ptr->parent;
             }
             ptr = ptr->parent;
          }
          return *this;
       }

       iterator operator--(int) {
          iterator tmp(*this);
          --(*this);
          return tmp;
       }

       iterator &operator--() {
          if (ptr == mp->tail) {
             if (mp->tail->left == nullptr) throw invalid_iterator();
             ptr = mp->tail->left;
             while (ptr->right != nullptr) ptr = ptr->right;
             return *this;
          }
          if (ptr->left != nullptr) {
             ptr = ptr->left;
             while (ptr->right != nullptr) ptr = ptr->right;
             return *this;
          }
          while (ptr->parent != mp->tail && ptr == ptr->parent->left) {
             ptr = ptr->parent;
          }
          if (ptr->parent == mp->tail) throw invalid_iterator();
          ptr = ptr->parent;
          return *this;
       }

       value_type &operator*() const { return *(ptr->data); }

       bool operator==(const iterator &rhs) const { return mp == rhs.mp && ptr == rhs.ptr; }

       bool operator==(const const_iterator &rhs) const;

       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

       value_type *operator->() const { return ptr->data; }
   };

   class const_iterator {
       friend class iterator;
       friend class map;
      private:
       const map *mp;
       node *ptr;
       const_iterator(const map *m, node *p) : mp(m), ptr(p) {}
      public:
       const_iterator() : mp(nullptr), ptr(nullptr) {}

       const_iterator(const const_iterator &other) : mp(other.mp), ptr(other.ptr) {}

       const_iterator(const iterator &other) : mp(other.mp), ptr(other.ptr) {}

       const_iterator &operator=(const const_iterator &other) {
          if (this == &other) return *this;
          mp = other.mp;
          ptr = other.ptr;
          return *this;
       }

       const_iterator &operator=(const iterator &other) {
          mp = other.mp;
          ptr = other.ptr;
          return *this;
       }

       const_iterator operator++(int) {
          const_iterator tmp(*this);
          ++(*this);
          return tmp;
       }

       const_iterator &operator++() {
          if (ptr == mp->tail) throw invalid_iterator();
          if (ptr->right != nullptr) {
             ptr = ptr->right;
             while (ptr->left != nullptr) ptr = ptr->left;
          } else {
             while (ptr->parent != mp->tail && ptr == ptr->parent->right) {
                ptr = ptr->parent;
             }
             ptr = ptr->parent;
          }
          return *this;
       }

       const_iterator operator--(int) {
          const_iterator tmp(*this);
          --(*this);
          return tmp;
       }

       const_iterator &operator--() {
          if (ptr == mp->tail) {
             if (mp->tail->left == nullptr) throw invalid_iterator();
             ptr = mp->tail->left;
             while (ptr->right != nullptr) ptr = ptr->right;
             return *this;
          }
          if (ptr->left != nullptr) {
             ptr = ptr->left;
             while (ptr->right != nullptr) ptr = ptr->right;
             return *this;
          }
          while (ptr->parent != mp->tail && ptr == ptr->parent->left) {
             ptr = ptr->parent;
          }
          if (ptr->parent == mp->tail) throw invalid_iterator();
          ptr = ptr->parent;
          return *this;
       }

       const value_type &operator*() const { return *(ptr->data); }

       bool operator==(const const_iterator &rhs) const { return mp == rhs.mp && ptr == rhs.ptr; }

       bool operator==(const iterator &rhs) const { return mp == rhs.mp && ptr == rhs.ptr; }

       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

       const value_type *operator->() const { return ptr->data; }
   };

   map() : cmp(), tail(new node), sz(0) {}

   map(const map &other) : cmp(other.cmp), tail(new node), sz(other.sz) {
      node *r = clone_rec(other.tail->left);
      tail->left = r;
      if (r != nullptr) r->parent = tail;
   }

   map &operator=(const map &other) {
      if (this == &other) return *this;
      node *r = clone_rec(other.tail->left);
      destroy_rec(tail->left);
      tail->left = r;
      if (r != nullptr) r->parent = tail;
      sz = other.sz;
      cmp = other.cmp;
      return *this;
   }

   ~map() {
      destroy_rec(tail->left);
      delete tail;
   }

   T &at(const Key &key) {
      node *r = find_node(key);
      if (r == nullptr) throw index_out_of_bound();
      return r->data->second;
   }

   const T &at(const Key &key) const {
      node *r = find_node(key);
      if (r == nullptr) throw index_out_of_bound();
      return r->data->second;
   }

   T &operator[](const Key &key) {
      node *r = find_node(key);
      if (r != nullptr) return r->data->second;
      node *nn = new node;
      nn->data = new value_type(key, T());
      tail->left = insert_rec(tail->left, nn);
      tail->left->parent = tail;
      ++sz;
      return nn->data->second;
   }

   const T &operator[](const Key &key) const {
      return at(key);
   }

   iterator begin() {
      node *r = tail->left;
      if (r == nullptr) return iterator(this, tail);
      while (r->left != nullptr) r = r->left;
      return iterator(this, r);
   }

   const_iterator cbegin() const {
      node *r = tail->left;
      if (r == nullptr) return const_iterator(this, tail);
      while (r->left != nullptr) r = r->left;
      return const_iterator(this, r);
   }

   iterator end() { return iterator(this, tail); }

   const_iterator cend() const { return const_iterator(this, tail); }

   bool empty() const { return sz == 0; }

   size_t size() const { return sz; }

   void clear() {
      destroy_rec(tail->left);
      tail->left = nullptr;
      sz = 0;
   }

   pair<iterator, bool> insert(const value_type &value) {
      node *r = find_node(value.first);
      if (r != nullptr) return pair<iterator, bool>(iterator(this, r), false);
      node *nn = new node;
      nn->data = new value_type(value);
      tail->left = insert_rec(tail->left, nn);
      tail->left->parent = tail;
      ++sz;
      return pair<iterator, bool>(iterator(this, nn), true);
   }

   void erase(iterator pos) {
      if (pos.mp != this || pos.ptr == tail) throw invalid_iterator();
      tail->left = erase_rec(tail->left, pos.ptr);
      if (tail->left != nullptr) tail->left->parent = tail;
      --sz;
      delete_node(pos.ptr);
   }

   size_t count(const Key &key) const {
      return find_node(key) == nullptr ? 0 : 1;
   }

   iterator find(const Key &key) {
      node *r = find_node(key);
      return r == nullptr ? iterator(this, tail) : iterator(this, r);
   }

   const_iterator find(const Key &key) const {
      node *r = find_node(key);
      return r == nullptr ? const_iterator(this, tail) : const_iterator(this, r);
   }
};

template<class Key, class T, class Compare>
inline bool map<Key, T, Compare>::iterator::operator==(const map<Key, T, Compare>::const_iterator &rhs) const {
   return mp == rhs.mp && ptr == rhs.ptr;
}

}

#endif

/**
 * \file map.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle maps
 */

#ifndef MAP_HH
#define MAP_HH

#include <pair.hh>
#include <rbtree.hh>
#
// FIXME: some STL functions are missing, I guess I'm lazy.
// TODO: add some documentation

include <rbtree.hh>

template<typename A, typename B, typename Compare = Less<A> >
class Map
  : public RbTree<Pair<A, B> >
{
  public:
    Map()
      : RbTree()
    { }

    ~Map()
    {
      clear();
    }

    bool copy(const Map<A, B, Compare> &map)
    {
      clear();
      return copy_internal(map);
    }

    B &operator [](const A &key)
    {
      Node *nit = find_internal(item);
      Assert::True(!nit);
      return nit->_item;
    }

    Pair<Iterator, bool> insert(const A &new_item)
    {
      Node *nit = NULL;

      if (insert_internal(new_item, &nit))
        return make_pair(Iterator(nit), false);
      else
        return make_pair(Iterator(nit), true);
    }

    Iterator find(const A &key) const
    {
      return Iterator(find_internal(item));
    }

  private:
    Compare _comp;

    bool inf(const A &a, const Pair<A, B> &b) const
    {
      return _comp(a, b.first);
    }

    bool eq(const A &a, const Pair<A, B> &b) const
    {
      return !inf(a, b) && !inf(b, a);
    }

    bool insert_internal(const A &key, Node **n)
    {
      Node *nit = _root;

      if (_root)
      {
        while (true)
        {
          if (eq(key, nit->_item))
          {
            *n = nit;
            return false;
          }

          if (inf(key, nit->_item))
          {
            if (!nit->_left)
            {
              nit->_left = new Node(item, n);
              nit = nit->_left;
              if (!nit)
              {
                *n = NULL;
                return false;
              }
              break;
            }

            nit = nit->_left;
          }
          else
          {
            if (!nit->_right)
            {
              nit->_right = new Node(item, n);
              nit = nit->_right;
              if (!nit)
              {
                *n = NULL;
                return false;
              }
              break;
            }

            nit = nit->_right;
          }
        }
      }
      else
      {
        nit = new Node(item, n);
        if (!nit)
        {
          *n = NULL;
          return false;
        }
        _root = nit;
      }

      insert_balance(nit);
      _size++;
      *n = nit;

      return true;
    }

    Node *find_internal(const A &key)
    {
      Node *nit = _root;

      while (nit)
      {
        if (eq(key, nit->_item))
          return nit;

        if (inf(key, nit->_item))
          nit = nit->_left;
        else
          nit = nit->_right;
      }

      return NULL;
    }

    Map &operator =(const Set<A, B, Compare> &set)
    {
      return *this;
    }

    Map (const Set<A, B, Compare> &set)
    { }
};

#endif /* !MAP_HH */

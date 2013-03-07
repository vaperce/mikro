/**
 * \file multimap.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle multimaps (maps with no unique key)
 */

#ifndef MULTIMAP_HH
#define MULTIMAP_HH

#include <pair.hh>
#include <rbtree.hh>

// FIXME: some STL functions are missing, I guess I'm lazy.
// TODO: add some documentation

template<typename A, typename B, typename Compare = Less<A> >
class MultiMap
  : public RbTree<Pair<A, B> >
{
  public:
    MultiMap()
      : RbTree<Pair<A, B> >()
    { }

    ~MultiMap()
    {
      RbTree<Pair<A, B> >::clear();
    }

    bool copy(const MultiMap<A, B, Compare> &map)
    {
      RbTree<Pair<A, B> >::clear();
      return copy_internal(map);
    }

    typename RbTree<Pair<A, B> >::Iterator insert(const Pair<A, B> &new_item)
    {
      return typename RbTree<Pair<A, B> >::Iterator(insert_internal(new_item));
    }

    typename RbTree<Pair<A, B> >::Iterator find(const A &key) const
    {
      return typename RbTree<Pair<A, B> >::Iterator(find_internal(key));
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

    typename RbTree<Pair<A, B> >::Node *insert_internal(const Pair<A, B> &item)
    {
      typename RbTree<Pair<A, B> >::Node *nit = RbTree<Pair<A, B> >::_root;

      if (RbTree<Pair<A, B> >::_root)
      {
        while (true)
        {
          if (inf(item.first, nit->_item))
          {
            if (!nit->_left)
            {
              nit->_left = new typename RbTree<Pair<A, B> >::Node(item, n);
              nit = nit->_left;
              if (!nit)
                return 0;
              break;
            }

            nit = nit->_left;
          }
          else
          {
            if (!nit->_right)
            {
              nit->_right = new typename RbTree<Pair<A, B> >::Node(item, n);
              nit = nit->_right;
              if (!nit)
                return 0;
              break;
            }

            nit = nit->_right;
          }
        }
      }
      else
      {
        nit = new typename RbTree<Pair<A, B> >::Node(item, n);
        if (!nit)
          return 0;
        RbTree<Pair<A, B> >::_root = nit;
      }

      insert_balance(nit);
      RbTree<Pair<A, B> >::_size++;

      return nit;
    }

    typename RbTree<Pair<A, B> >::Node *find_internal(const A &key)
    {
      typename RbTree<Pair<A, B> >::Node *nit = RbTree<Pair<A, B> >::_root;

      while (nit)
      {
        if (eq(key, nit->_item))
          return nit;

        if (inf(key, nit->_item))
          nit = nit->_left;
        else
          nit = nit->_right;
      }

      return 0;
    }

    MultiMap &operator =(const MultiMap<A, B, Compare> &map)
    {
      return *map;
    }

    MultiMap (const MultiMap<A, B, Compare> &map)
    {
      map;
    }
};

#endif /* !MAP_HH */

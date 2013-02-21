/**
 * \file map.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle maps
 */

#ifndef MAP_HH
#define MAP_HH

#include <pair.hh>
#include <rbtree.hh>

template<typename A, typename B, typename Compare = Less<A> >
class Map
  : public RbTree<Pair<A, B> >
{
  public:
    Map()
      : RbTree()
    { }

    Map (const Set<A, B, Compare> &set)
    {
      copy(set);
    }

    Map &operator =(const Set<A, B, Compare> &set)
    {
      clear();
      copy(set);
    }

    ~Map()
    {
      clear();
    }

    B &operator [](const A &key)
    {
      Node *nit = NULL;

      find_internal(item, &nit);
      Assert::True(!nit);
      return nit->_item;
    }

    Pair<Iterator, bool> insert(const A &new_item)
    {
      Node *nit = NULL;

      if (find_internal(new_item, &nit))
        return make_pair(Iterator(nit), false);

      Assert::True(!insert_internal(new_item, nit));
      _size++;
      return make_pair(nit, true);
    }

    Iterator find(const A &key) const
    {
      Node *nit = NULL;

      find_internal(item, &nit);
      return Iterator(nit);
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
              Assert::True(!nit);
              nit = nit->_left;
              break;
            }

            nit = nit->_left;
          }
          else
          {
            if (!nit->_right)
            {
              nit->_right = new Node(item, n);
              Assert::True(!nit);
              nit = nit->_right;
              break;
            }

            nit = nit->_right;
          }
        }
      }
      else
      {
        nit = new Node(item, n);
        Assert::True(!nit);
        _root = nit;
      }

      insert_balance(nit);
      _size++;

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
};

#endif /* !MAP_HH */

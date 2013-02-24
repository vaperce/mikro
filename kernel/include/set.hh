/**
 * \file set.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle sets
 */

#ifndef SET_HH
#define SET_HH

#include <rbtree.hh>

// FIXME: some STL functions are missing, I guess I'm lazy.
// TODO: add some documentation

template<typename A, typename Compare = Less<A> >
class Set
  : public RbTree<A>
{
  public:
    Set()
      : RbTree()
    { }

    ~Set()
    {
      clear();
    }

    bool copy(const Set<A, Compare> &set)
    {
      clear();
      return copy_internal(set);
    }

    Pair<Iterator, bool> insert(const A &new_item)
    {
      Node *nit = NULL;

      if (insert_internal(new_item, &nit))
        return make_pair(Iterator(nit), false);
      else
        return make_pair(Iterator(nit), true);
    }

    Iterator find(const A &item) const
    {
      return Iterator(find_internal(item));
    }

  private:
    Compare _comp;

    bool inf(const A &a, const A &b) const
    {
      return _comp(a, b);
    }

    bool eq(const A &a, const A &b) const
    {
      return !inf(a, b) && !inf(b, a);
    }

    bool insert_internal(const A &item, Node **n)
    {
      Node *nit = _root;

      if (_root)
      {
        while (true)
        {
          if (eq(nit->_item, item))
          {
            *n = nit;
            return false;
          }

          if (inf(item, nit->_item))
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

    Node *find_internal(const A &item)
    {
      Node *nit = _root;

      while (nit)
      {
        if (eq(nit->_item, item))
          return nit;

        if (inf(item, nit->_item))
          nit = nit->_left;
        else
          nit = nit->_right;
      }

      return NULL;
    }


    Set (const Set<A, Compare> &set)
    { }

    Set &operator =(const Set<A, Compare> &set)
    {
      return *this;
    }
};

#endif /* !SET_HH */

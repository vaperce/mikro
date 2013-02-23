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

    Set (const Set<A, Compare> &set)
    {
      copy(set);
    }

    Set &operator =(const Set<A, Compare> &set)
    {
      clear();
      copy(set);
    }

    ~Set()
    {
      clear();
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
};

#endif /* !SET_HH */

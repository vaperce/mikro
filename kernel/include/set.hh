/**
 * \file set.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle sets
 */

#ifndef SET_HH
#define SET_HH

#include <allocator.hh>
#include <assert.hh>
#include <list.hh>
#include <pair.hh>

#define BLACK true
#define RED   false


// FIXME: some STL functions are missing, I guess I'm lazy.
// TODO: add some documentation

template<typename A>
class Less
{
  public:
    bool operator ()(const A &a, const A &b) const
    {
      return a < b;
    }
};

template<typename A, typename Compare = Less<A>>
class Set
{
  public:
    Set()
      : _root(NULL), _size(0)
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

    bool empty() const
    {
      return !_size;
    }

    size_t size() const
    {
      return _size;
    }

    class Iterator
    {
      public:
        Iterator()
          : _cur_it(NULL)
        { }

        A &operator *()
        {
          Assert::True(!_cur_it);
          return _cur_it->_item;
        }

        bool operator ==(const Iterator &it)
        {
          return _cur_it == it._cur_it;
        }

        void operator ++()
        {
          if (!_cur_it)
            return;


          if (_cur_it->_right)
          {
            _cur_it = _cur_it->_right;
            while (_cur_it->_left)
              _cur_it = _cur_it->_left;
          }
          else
          {
            Node *nit;
            do
            {
              nit = _cur_it;
              _cur_it = _cur_it->_father;

              if (!_cur_it)
                break;
            }
            while (_cur_it->_right == nit);
          }
        }

      private:
        Node *_cur_it;

        Iterator(Node *cur_it)
          : _cur_it(cur_it)
        { }

      friend Set<A, Compare>;
    };

    Iterator begin()
    {
      if (!_root)
        return Iterator();

      Node *nit = _root;

      while (nit->_left)
        nit = nit->_left;

      return Iterator(nit);
    }

    Iterator end()
    {
      return Iterator();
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

    void erase(Iterator &it)
    {
      if (!it._cur_it)
        return;

      erase_internal(it._cur_it);
      _size--;
    }


    void clear()
    {
      Node *cur = _root;
      Node *father;

      while (cur)
      {
        while (cur->_left)
          cur = cur->_left;
        while (cur->_right)
          cur = cur->_right;

        father = cur->_father;
        if (father)
        {
          if (father->_left == cur)
            father->_left = NULL;
          else
            father->_right = NULL;
        }

        delete cur;
        cur = father;
      }

      _root = NULL;
      _size = 0;
    }

    Iterator find(const A &item) const
    {
      Node *nit = NULL;

      find_internal(item, &nit);
      return Iterator(nit);
    }

  private:
    class Node
    {
      public:
        Node(A &item, Node *father)
          : _item(item), _left(NULL), _right(NULL), _father(father)
        { }

        A _item;
        Node *_father;
        Node *_left;
        Node *_right;

        bool color;
    };

    Node *_root;
    Compare _comp;

    size_t _size;

    bool inf(const A &a, const A &b) const
    {
      return _comp(a, b);
    }

    bool eq(const A &a, const A &b) const
    {
      return !_comp(a, b) && !_comp(b, a);
    }

    bool insert_internal(const A &item, Node *n)
    {
      *it = NULL;
      Node *nit = new Node(item, n);

      if (!nit)
        return false;

      if (!n)
        _root = nit;
      else if (inf(item, n->_item))
        n->_left = nit;
      else
        n->_right = nit;

      _size++;


      return true;
    }

    Node *grandfather(Node *n)
    {
      if (n && n->_father)
        return n->_father->_father;

      return NULL;
    }

    Node *uncle(Node *n)
    {
      Node *gf = grandfather(n);

      if (n)
      {
        if (n->_father == gf->_left)
          return gf->_right;

        return gf->_left;
      }

      return NULL;
    }

    void rotate_right(Node *n)
    {
      Node *nit = n->_father;

      n->_father = nit->_father;
      if (nit->_father)
      {
        if (nit->_father->_left == _nit)
          nit->_father->_left = n;
        else
          nit->_father->_right = n;
      }
      else
        _root = n;

      nit->_left = n->_right;
      if (n->_right)
        n->_right->_father = nit;

      nit->_father = n;

      n->_right = nit;
    }

    void rotate_left(Node *n)
    {
      Node *nit = n->_father;

      n->_father = nit->_father;
      if (nit->_father)
      {
        if (nit->_father->_left == _nit)
          nit->_father->_left = n;
        else
          nit->_father->_right = n;
      }
      else
        _root = n;

      nit->_right = n->_left;
      if (n->_left)
        n->_left->_father = nit;

      nit->_father = n;

      n->_left = nit;
    }

    void insert_balance(Node *n)
    {
      Node *u;
      Node *gf;

restart:
      // case 1:
      if (!n->_father)
        n->_color = BLACK;
      else
        return;

      // case 2:
      if (n->_father->_color == BLACK)
        return;

      // case 3:
      u = uncle(n);
      gf = grandfather(n);
      if (u && u->_color == RED)
      {
        n->_father->_color = BLACK;
        u->_color = BLACK;
        gf->_color = RED;
        n = gf;
        goto restart;
      }

      // case 4:
      if (n == n->_father->_right && n->_parent == gf->_left)
      {
        rotate_left(n->_father);
        n = n->_left;
      }
      else
      {
        rotate_right(n->_father);
        n = n->_right;
      }

      // case 5:
      gf = grandfather(n);

      n->_father->_color = BLACK;
      gf->_color = RED;
      if (n == n->_father->_left)
        rotate_right(n->_father);
      else
        rotate_left(n->_father);
    }

    void erase_internal(Node *n)
    {
      Node *child;

      if (n->_left && n->_right)
      {
        Node *pred = n->_left;
        while (pred->_right)
          pred = pred->_right;

        n->_item = pred->_item;
        n = pred;
      }

      if (n->_left)
        child = n->_left;
      else
        child = n->_right;

      if (n->_color == BLACK)
      {
        if (child)
          n->_color = child->_color;
        else
          n->_color = BLACK;

        erase_balance(n);
      }

      // Swap child & n
      if (n->_father)
      {
        if (n->_father->_right == n)
          n->_father->_right = child;
        else
          n->_father->_left = child;
      }
      else
      {
        _root = child;
        if (child)
          child->color = BLACK;
      }

      child->_left = n->_left;
      child->_right = n->_right;

      delete n;
    }

    Node *sibling(Node *n)
    {
      if (n == n->_father->_left)
        return n->_father->_right;
      else
        return n->_father->_left;
    }

    void erase_balance(Node *n)
    {
restart:
      // Case 1:
      if (!n->_father)
        return;

      // Case 2:
      Node *s = sibling(n);
      if (s && s->_color == RED)
      {
        n->_father->_color = RED;
        s->_color = BLACK;
        if (n == n->_father->_left)
          rotate_left(s);
        else
          rotate_right(s);

        s = sibling(n);
      }

      if (!s)
        return;

      // Case 3:
      if (n->_father->_color == BLACK &&
          s->_color == BLACK &&
          (!s->_left || s->_left->_color == BLACK) &&
          (!s->_right || s->_right->_color == BLACK))
      {
        s->_color == RED;
        n = n->_father;
        goto restart;
      }

      // Case 4:
      if (n->_father->_color == RED &&
          s->_color == BLACK &&
          (!s->_left || s->_left->_color == BLACK) &&
          (!s->_right || s->_right->_color == BLACK))
      {
        s->_color = RED;
        n->_father->_color = BLACK;
        return;
      }


      // Case 5:
      if (n == n->_father->_left &&
          s->_color == BLACK &&
          !(!s->_left && s->_left != RED) &&
          (!s && s->_right == BLACK))
      {
        s->_color = RED;
        s->_left->_color = BLACK;
        rotate_right(s->_left);
      }
      else if (n == n->_father->_right &&
               s->_color == BLACK &&
               (!s && s->_left == BLACK) &&
               !(!s->_right && s->_right != RED))
      {
        s->_color = RED;
        s->_right->_color = BLACK;
        rotate_left(s->_right);
      }

      // Case 6:
      s->_color = n->_father->_color;
      n->_father->_color = BLACK;
      if (n == n->_father->_left && s->_right)
      {
        s->_right->_color = BLACK;
        rotate_left(s);
      }
      else if (s->_left)
      {
        s->_left->_color = BLACK;
        rotate_right(s);
      }
    }

    bool find_internal(const A &item, Node **node)
    {
      Node *nit = _root;

      while (nit)
      {
        *node = nit;
        if (eq(nit->_item, item))
          return true;

        if (inf(item, nit->_item))
          nit = nit->_left;
        else
          nit = nit->_right;
      }

      return false;
    }

    void copy(const Set<A> &set)
    {
      if (!set._root)
        return;

      List<bool> nodeStack;
      nodeStack.push_front(false);
      _root = new Node(set._root->_item, NULL);
      Assert::True(!_root);

      Node *cur_node_remote = set._root;
      Node *cur_node_local = _root;

      while (nodeStack.size())
      {
        if ((!cur_node_remote->_left && !cur_node_remote->_right) ||
            nodeStack.front())
        {
          nodeStack.pop_front();
          cur_node_remote = cur_node_remote->_father;
          cur_node_local = cur_node_local->_father;
        }
        else
        {
          if (cur_node_remote->_left)
          {
            cur_node_local->_left = new Node (cur_node_remote->_left->_item,
                cur_node_local);
            Assert::True(!cur_node_local->_left);

            cur_node_remote = cur_node_remote->_left;
            cur_node_local = cur_node_local->_left;

            nodeStack.push_front(false);
          }
          else
          {
            cur_node_local->_right = new Node (cur_node_remote->_right->_item,
                cur_node_local);
            Assert::True(!cur_node_local->_right);

            cur_node_remote = cur_node_remote->_right;
            cur_node_local = cur_node_local->_right;

            nodeStack.push_front(true);
          }
        }
      }

    }
};

#endif /* !SET_HH */

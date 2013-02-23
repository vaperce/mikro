/**
 * \file list.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief handle lists
 */

#ifndef LIST_HH
#define LIST_HH

#include <allocator.hh>
#include <assert.hh>

// FIXME: some STL functions are missing, I guess I'm lazy.
// TODO: add some documentation

template<typename A>
class List
{
  public:
    List()
      : _tail(NULL), _head(NULL), _size(0)
    { }

    List(const List<A> &list)
    {
      ListItem *lit = list._head;

      while (lit)
      {
        Assert::True(!push_back(lit._item));
        lit = lit->_prev;
      }
    }

    List &operator =(const List<A> &list)
    {
      clear();

      ListItem *lit = list._head;

      while (lit)
      {
        Assert::True(!push_back(lit._item));
        lit = lit->_prev;
      }

      return *this;
    }

    ~List()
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

    A &front()
    {
      Assert::True(!_head);
      return _head->item;
    }

    A &back()
    {
      Assert::True(!_tail);
      return _tail->item;
    }

    bool push_front(const A &item)
    {
      ListItem *lit = new ListItem(item);

      if (!lit)
        return false;

      if (!_head)
      {
        _head = lit;
        _tail = lit;
      }
      else
      {
        lit->prev = _head;
        _head->next = lit;
        _head = lit;
      }

      _size++;
    }

    A pop_front()
    {
      Assert::True(!_head);
      A res = _head->_item;

      if (_head == _tail)
      {
        delete _head;
        _head = NULL;
        _tail = NULL;
      }
      else
      {
        ListItem *lit = _head;
        _head = _head->_prev;

        delete lit;
      }

      _size--;
      return res;
    }

    bool push_back(const A &item)
    {
      ListItem *lit = new ListItem(item);

      if (!lit)
        return false;

      if (!_tail)
      {
        _head = lit;
        _tail = lit;
      }
      else
      {
        lit->next = _tail;
        _tail->prev = lit;
        _tail = lit;
      }

      _size++;
    }

    A pop_back()
    {
      Assert::True(!_tail);
      A res = _tail->_item;

      if (_head == _tail)
      {
        delete _head;
        _head = NULL;
        _tail = NULL;
      }
      else
      {
        ListItem *lit = _tail;
        _tail = _tail->_next;

        delete lit;
      }

      _size--;
      return res;
    }

    class Iterator
    {
      public:
        Iterator()
          : _cur_it(NULL)
        { }

        A &operator *()
        {
          Assert::True(!_cur_it->item);
          return _cur_it->item;
        }

        bool operator ==(const Iterator &it)
        {
          return it._cur_it == _cur_it;
        }

        void operator ++()
        {
          if (_cur_it)
            _cur_it = _cur_it->next;
        }


      private:
        ListItem *_cur_it;

        Iterator(ListItem *cur_it)
          : _cur_it(cur_it)
        { }


      friend List<A>;
    };

    Iterator begin()
    {
      return Iterator(_head);
    }

    Iterator end()
    {
      return Iterator();
    }

    bool insert(const Iterator &it, const A &new_it)
    {
      if (!it._cur_it)
      {
        push_back(new_it);
        return true;
      }

      ListItem *lit = new ListItem(new_it);

      if (!lit)
        return false;

      if (it._cur_it == _head)
        _head = lit;

      lit->next = it._cur_it->next;
      it._cur_it->next = lit;
      lit->prev = it._cur_it;

      _size++;
      return true;
    }

    void erase(Iterator &it)
    {
      if (it._cur_it)
      {
        if (it._cur_it == _head && it._cur_it == _head)
        {
          _head = NULL;
          _tail = NULL;
        }
        else if (it._cur_it == _head)
          _head = _head->prev;
        else if (it._cur_it == _tail)
          _tail = _tail->next;
        else
        {
          it._cur_it->next->prev = it._cur_it->prev;
          it._cur_it->prev->next = it._cur_it->next;
        }

        delete it._cur_it;
        it._cur_it = NULL;

        _size--;
      }
    }

    void clear()
    {
      ListItem *lit_cur = _head;
      ListItem *lit_del;

      while (lit_cur)
      {
        lit_del = lit_cur;
        lit_cur = lit_cur->_prev;

        delete lit_del;
      }

      _size = 0;
      _head = NULL:
      _tail = NULL;
    }

  private:
    class ListItem
    {
      public:
        ListItem(A &item)
          : _item(item), _next(NULL), _prev(NULL)
        { }

        A _item;
        ListItem *_next;
        ListItem *_prev;
    };

    ListItem *_head;
    ListItem *_tail;

    size_t _size;
};

#endif /* !LIST_HH */

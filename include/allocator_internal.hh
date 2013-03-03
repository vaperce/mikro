/**
 * \file allocator_internal.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief internal functions needed to allocate memory
 */

#ifndef ALLOCATOR_INTERNAL_HH
#define ALLOCATOR_INTERNAL_HH

#include <types.hh>

class KernelAllocator
{
  public:
    KernelAllocator()
      : _list(0)
    {
      _pageHandler = &_pHStart;
    }

    void init();

    void startParameter(unsigned long paddrStart, unsigned long paddrEnd)
    {
      _pHStart.init(paddrStart, paddrEnd);
    }

    void pagingOK()
    {
      _pageHandler = &_pHKernel;
    }

  private:
    struct PageHandler
    {
      virtual void *getPage() = 0;
      //virtual void leavePage(void *) = 0;
    };

    class PageHandlerStart
      : public PageHandler
    {
      public:
        PageHandlerStart()
          : _paddrEnd(0), _curPage(0)
        { }

        void init(unsigned long paddrStart, unsigned long paddrEnd)
        {
          _curPage = paddrStart;
          _paddrEnd = paddrEnd;
        }

        virtual void *getPage();
        //virtual void leavePage(void *p)

      private:
        unsigned long _paddrEnd;
        unsigned long _curPage;
    };

    class PageHandlerKernel
      : public PageHandler
    {
      public:
        virtual void *getPage();
        //virtual void leavePage(void *p);
    };

    struct AllocStatus
    {
      AllocStatus *next;
      unsigned int size;
    };

    AllocStatus *_list;

    PageHandlerStart _pHStart;
    PageHandlerKernel _pHKernel;

    PageHandler *_pageHandler;

    void *allocate(size_t size);
    void deallocate(void *p);

    friend void *operator new(size_t size);
    friend void operator delete(void *p);

    void *setNew(AllocStatus *as, unsigned int av_size, unsigned int size);
};

extern KernelAllocator kAllocator;

#endif /* !ALLOCATOR_INTERNAL_HH */

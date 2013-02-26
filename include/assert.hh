/**
 * \file assert.hh
 * \author Victor Aperce <viaxxx@lse.epita.fr>
 * \brief contains all asserts routines
 */

#ifndef ASSERT_HH
#define ASSERT_HH

class Assert
{
  public:
    /**
     * \fn True
     * \brief assert if expression is true
     *
     * \param expr boolean expression
     */
    static void True(bool expr)
    {
      if (expr)
        ;
      // TODO: do something clever
    }

    /**
     * \fn False
     * \brief assert if expression is false
     *
     * \param expr boolean expression
     */
    static void False(bool expr)
    {
      if (expr)
        ;
      // TODO: do something clever
    }
};
#endif /* !ASSERT_HH */

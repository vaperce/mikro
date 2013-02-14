/*
 * File: utils.c
 * Author: Julien Freche <julien.freche@lse.epita.fr>
 *
 * Description: Some tools useful for the bootloader
 *
 */

void* memcpy(void* s1, void* s2, unsigned int n)
{
  char* s1c = (char*)s1;
  char* s2c = (char*)s2;

  for ( ; n; s1c++, s2c++, n--)
    s1c[0] = s2c[0];

  return s1;
}

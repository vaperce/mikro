void *__dso_handle = 0;

int __cxa_atexit(void (*destructor) (void *), void *arg, void *dso)
{
  (void)destructor;
  (void)arg;
  (void)dso;
  /* FIXME */

  return 0;
}

void __cxa_finalize(void *f)
{
  (void)f;
  /* FIXME */
}

#include <errno.h>
#include <sys/stat.h>
#include <stdint.h>

extern uint32_t _end;
extern uint32_t _estack;
extern uint32_t _Min_Heap_Size;

void *_sbrk(ptrdiff_t incr)
{
  static uint8_t *heap_end;
  uint8_t *prev_heap_end;

  if (heap_end == 0) {
    heap_end = (uint8_t *)&_end;
  }

  prev_heap_end = heap_end;
  if ((uint32_t)(heap_end + incr) > (uint32_t)((uint8_t *)&_estack - _Min_Heap_Size)) {
    errno = ENOMEM;
    return (void *)-1;
  }

  heap_end += incr;
  return (void *)prev_heap_end;
}

int _close(int file)
{
  (void)file;
  return -1;
}

int _fstat(int file, struct stat *st)
{
  (void)file;
  st->st_mode = S_IFCHR;
  return 0;
}

int _isatty(int file)
{
  (void)file;
  return 1;
}

int _lseek(int file, int ptr, int dir)
{
  (void)file;
  (void)ptr;
  (void)dir;
  return 0;
}

int _read(int file, char *ptr, int len)
{
  (void)file;
  (void)ptr;
  (void)len;
  return 0;
}

int _write(int file, char *ptr, int len)
{
  (void)file;
  (void)ptr;
  return len;
}

void _exit(int status)
{
  (void)status;
  while (1) {
  }
}

int _kill(int pid, int sig)
{
  (void)pid;
  (void)sig;
  errno = EINVAL;
  return -1;
}

int _getpid(void)
{
  return 1;
}

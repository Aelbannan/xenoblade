/******************************************************************************
 *
 *  utl.h - BTA utility functions (utl.c).
 *
 ******************************************************************************/
#ifndef UTL_H
#define UTL_H

#ifdef __cplusplus
extern "C"
{
#endif

/* Frees the GKI buffer *p points to, if there is one, and clears the pointer. */
extern void utl_freebuf(void **p);

#ifdef __cplusplus
}
#endif

#endif /* UTL_H */

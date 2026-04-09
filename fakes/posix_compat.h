/*
 * posix_compat.h
 * POSIX compatibility layer for Windows/MSVC
 */

#ifndef POSIX_COMPAT_H_
#define POSIX_COMPAT_H_

#ifdef _MSC_VER
// MSVC uses strtok_s instead of strtok_r
#define strtok_r strtok_s
#endif

#endif /* POSIX_COMPAT_H_ */
